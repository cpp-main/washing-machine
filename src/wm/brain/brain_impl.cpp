/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "brain_impl.h"

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/base/defines.h>

#include "actions/wash_program_action.h"
#include "common/display_name.h"

namespace hevake {
namespace washing_machine {

namespace {
std::string FaultReasonDisplay(int code, const std::string &message)
{
  if (code >= static_cast<int>(FaultCode::kLidOpen) && code <= static_cast<int>(FaultCode::kMotorFault))
    return DisplayName(static_cast<FaultCode>(code));
  return message.empty() ? std::to_string(code) : message;
}
}


BrainImpl::BrainImpl(AppContext &app_ctx, Brain::Parent &parent)
  : SubModule("brain", app_ctx)
  , parent_(parent)
{
  tick_timer_ = ctx().loop()->newTimerEvent("brain_tick");
  idle_sleep_timer_ = ctx().loop()->newTimerEvent("brain_idle_sleep");
}

BrainImpl::~BrainImpl()
{
  CHECK_DELETE_RESET_OBJ(work_action_);
  CHECK_DELETE_RESET_OBJ(idle_sleep_timer_);
  CHECK_DELETE_RESET_OBJ(tick_timer_);
}

bool BrainImpl::onInit(const tbox::Json &js)
{
  (void)js;

  initSm();
  initShell();
  return true;
}

bool BrainImpl::onStart()
{
  tick_timer_->initialize(std::chrono::milliseconds(app_ctx_.spine().tickMs()),
                          tbox::event::Event::Mode::kPersist);
  tick_timer_->setCallback([this] { onTick(); });
  tick_timer_->enable();

  main_sm_.start();
  event_publisher_.subscribe(this);
  is_lid_open_ = app_ctx_.hmi().isLidOpen();

  idle_sleep_timer_->setCallback([this] {
    if (currentMainState() == MainState::kIdle) {
      LogDbg("[BRAIN] Idle timeout, entering sleep");
      publishEvent(EventId::kSleepRequested);
    }
  });

  return true;
}

void BrainImpl::onStop()
{
  event_publisher_.unsubscribe(this);
  tick_timer_->disable();
  main_sm_.stop();

  if (work_action_ != nullptr)
    work_action_->forceStop();
  CHECK_DELETE_RESET_OBJ(work_action_);
}

void BrainImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);

  js["main_state"] = ToString(currentMainState());
  js["work_state"] = ToString(workState());
  js["power_mode"] = ToString(power_mode_);
  js["fault_code"] = static_cast<int>(active_fault_);
  js["remaining_secs"] = getRemainingSecs();
  js["is_lid_open"] = is_lid_open_;
  js["fault_water_level"] = fault_water_level_;
  js["last_mode"] = ToString(last_mode_);
  js["last_work_succ"] = last_work_succ_;
  js["last_reported_minutes"] = last_reported_minutes_;
  js["last_reported_action"] = last_reported_action_;

  if (work_action_ != nullptr)
    work_action_->toJson(js["work_action"]);
}

MainState BrainImpl::currentMainState() const
{
  const auto state_id = main_sm_.currentState();
  if (state_id < 0)
    return MainState::kIdle;
  return static_cast<MainState>(state_id);
}

WorkState BrainImpl::workState() const
{
  switch (currentMainState()) {
    case MainState::kWorking: return WorkState::kRunning;
    case MainState::kPaused:  return WorkState::kPaused;
    case MainState::kIdle:
    case MainState::kSleeping:
      break;
  }
  return WorkState::kIdle;
}

void BrainImpl::publishEvent(EventId event_id, const void *extra_data)
{
  LogDbg("[BRAIN] event: %s", ToString(event_id));
  const TboxEvent event(event_id, extra_data);

  //! 传感器事件只广播给订阅者，不驱动主状态机。
  //! 动作在启动/恢复时会同步操作执行机构并触发传感器事件，
  //! 如果此时再调用 main_sm_.run() 会造成状态机递归调用。
  if (event_id != EventId::kWaterLevelChanged &&
      event_id != EventId::kDrumRotationChanged) {
    main_sm_.run(event);
  }

  event_publisher_.publish(event);
}

void BrainImpl::startWork()
{
  //! 上一个动作已结束，可以安全删除
  if (work_action_ != nullptr)
    work_action_->forceStop();
  CHECK_DELETE_RESET_OBJ(work_action_);

  active_fault_ = FaultCode::kNone;
  last_work_succ_ = false;
  last_reported_minutes_ = 0xFFFFFFFF;
  last_reported_action_.clear();

  last_mode_ = app_ctx_.hmi().washMode();
  const int water_level = app_ctx_.hmi().waterLevel();

  work_action_ = new WashProgramAction(*this, last_mode_, water_level);
  work_action_->setFinishCallback(
    [this](bool is_succ, const tbox::flow::Action::Reason &reason,
           const tbox::flow::Action::Trace &trace) {
      onWorkActionFinished(is_succ, reason, trace);
    });
  work_action_->setBlockCallback(
    [this](const tbox::flow::Action::Reason &reason,
           const tbox::flow::Action::Trace &trace) {
      onWorkActionBlocked(reason, trace);
    });

  LogImportant("[BRAIN] Starting %s, target water level %d", ToString(last_mode_), water_level);
  app_ctx_.recorder().important(std::string("开始") + DisplayName(last_mode_) +
                                "，水位 " + std::to_string(water_level) + " 档");

  if (!work_action_->start()) {
    LogErr("[BRAIN] Failed to start wash program action");
    app_ctx_.recorder().error("启动洗衣程序动作失败");
    ctx().loop()->runNext([this] { publishEvent(EventId::kWorkFailed); });
    return;
  }

  reportRemainingTime();
}

void BrainImpl::pauseWork()
{
  if (work_action_ != nullptr)
    work_action_->forcePause();

  LogImportant("[BRAIN] Paused");
  app_ctx_.recorder().important("用户暂停");
  reportRemainingTime();
}

void BrainImpl::resumeWork()
{
  if (active_fault_ == FaultCode::kMotorFault) {
    auto code = active_fault_;
    active_fault_ = FaultCode::kNone;
    app_ctx_.solveFault(code);
    LogDbg("[BRAIN] Fault %02d cleared by continue key", static_cast<int>(code));
    app_ctx_.recorder().info("继续键清除电机故障");
  }

  if (work_action_ != nullptr)
    work_action_->resume();

  LogImportant("[BRAIN] Resumed");
  app_ctx_.recorder().important("用户继续");
  reportRemainingTime();
}

void BrainImpl::stopWork()
{
  LogImportant("[BRAIN] User stopped current task");
  app_ctx_.recorder().important("用户停止当前任务");

  last_work_succ_ = false;

  if (work_action_ != nullptr)
    work_action_->forceStop();

  //! 停止任务时清除当前故障
  if (active_fault_ != FaultCode::kNone) {
    auto code = active_fault_;
    active_fault_ = FaultCode::kNone;
    app_ctx_.solveFault(code);
  }

  last_reported_action_.clear();
}

void BrainImpl::enterIdle()
{
  LogDbg("[BRAIN] Enter idle");
  startIdleSleepTimer();
}

void BrainImpl::exitIdle()
{
  LogDbg("[BRAIN] Exit idle");
  stopIdleSleepTimer();
}

void BrainImpl::onMainStateChanged(MainState from, MainState to)
{
  (void)from;
  (void)to;

  //! 先切换状态再刷新数值，避免显示器闪一下 [00]
  reportWorkState();
  reportRemainingTime();
  reportCurrentAction();
}

void BrainImpl::enterSleep()
{
  power_mode_ = PowerMode::kSleep;
  app_ctx_.spine().setPowerMode(PowerMode::kSleep);
  parent_.on_Brain_powerModeChanged(power_mode_);

  LogDbg("[BRAIN] Enter sleep mode");
  app_ctx_.recorder().important("进入休眠模式");
}

void BrainImpl::wakeUp()
{
  app_ctx_.spine().setPowerMode(PowerMode::kWork);
  power_mode_ = PowerMode::kWork;
  parent_.on_Brain_powerModeChanged(power_mode_);

  LogDbg("[BRAIN] Wake up to work mode");
  app_ctx_.recorder().important("退出休眠模式，进入工作模式");
}

void BrainImpl::startIdleSleepTimer()
{
  const auto &cfg = app_ctx_.config();
  int sim_secs = cfg.idle_sleep_secs;
  if (sim_secs < 1)
    sim_secs = 1;

  int time_scale = cfg.sim_time_scale;
  if (time_scale < 1)
    time_scale = 1;

  //! 空闲时长按仿真时间计算，转换为真实毫秒
  int64_t real_ms = static_cast<int64_t>(sim_secs) * 1000 / time_scale;
  if (real_ms < 1)
    real_ms = 1;

  idle_sleep_timer_->disable();
  idle_sleep_timer_->initialize(std::chrono::milliseconds(real_ms),
                                tbox::event::Event::Mode::kOneshot);
  idle_sleep_timer_->enable();
  LogDbg("[BRAIN] Idle sleep timer started: %d sim seconds (%lld ms real, scale %d)",
          sim_secs, static_cast<long long>(real_ms), time_scale);
}

void BrainImpl::stopIdleSleepTimer()
{
  idle_sleep_timer_->disable();
}

void BrainImpl::onWorkActionFinished(bool is_succ,
                                     const tbox::flow::Action::Reason &reason,
                                     const tbox::flow::Action::Trace &trace)
{
  (void)trace;
  last_work_succ_ = is_succ;

  if (is_succ) {
    LogDbg("[BRAIN] Wash program finished");
    app_ctx_.recorder().important("洗衣程序完成");
  } else {
    LogErr("[BRAIN] Wash program failed, reason: %d %s", reason.code, reason.message.c_str());
    app_ctx_.recorder().error("洗衣程序失败，原因：" + FaultReasonDisplay(reason.code, reason.message));
  }

  publishEvent(is_succ ? EventId::kWorkFinished : EventId::kWorkFailed);
}

void BrainImpl::onWorkActionBlocked(const tbox::flow::Action::Reason &reason,
                                    const tbox::flow::Action::Trace &trace)
{
  (void)trace;

  FaultCode code = static_cast<FaultCode>(reason.code);
  if (code < FaultCode::kLidOpen || code > FaultCode::kMotorFault) {
    LogErr("[BRAIN] Invalid fault code: %d", reason.code);
    code = FaultCode::kMotorFault;
  }

  raiseFault(code);
  publishEvent(EventId::kWorkBlocked);
}

void BrainImpl::raiseFault(FaultCode code)
{
  if (active_fault_ != FaultCode::kNone)
    return;

  active_fault_ = code;

  auto &spine = app_ctx_.spine();
  spine.stopMotor();
  fault_water_level_ = spine.waterLevel();

  //! 进水/排水堵塞时保持对应阀门打开，等待水位变化后自动消除
  if (code == FaultCode::kInletBlocked) {
    spine.setDrainValve(Valve::kClose);
    spine.setInletValve(Valve::kOpen);
  } else if (code == FaultCode::kDrainBlocked) {
    spine.setInletValve(Valve::kClose);
    spine.setDrainValve(Valve::kOpen);
  } else {
    spine.setInletValve(Valve::kClose);
    spine.setDrainValve(Valve::kClose);
  }

  LogWarn("[BRAIN] Fault %02d occurred: %s", static_cast<int>(code), ToString(code));
  app_ctx_.occurFault(code);
}

void BrainImpl::checkFaultAutoClear()
{
  if (active_fault_ == FaultCode::kNone)
    return;

  if (currentMainState() != MainState::kPaused)
    return;

  auto &spine = app_ctx_.spine();

  bool is_cleared = false;
  switch (active_fault_) {
    case FaultCode::kLidOpen:
      is_cleared = !is_lid_open_;
      break;
    case FaultCode::kInletBlocked:
      is_cleared = spine.waterLevel() > fault_water_level_;
      break;
    case FaultCode::kDrainBlocked:
      is_cleared = spine.waterLevel() < fault_water_level_;
      break;
    case FaultCode::kMotorFault:
    case FaultCode::kNone:
      break;
  }

  if (!is_cleared)
    return;

  auto code = active_fault_;
  active_fault_ = FaultCode::kNone;

  spine.setInletValve(Valve::kClose);
  spine.setDrainValve(Valve::kClose);
  app_ctx_.solveFault(code);

  LogDbg("[BRAIN] Fault %02d auto-cleared; press start/pause to continue", static_cast<int>(code));
  app_ctx_.recorder().important(std::string("故障已自动消除：") + DisplayName(code));
  reportRemainingTime();
}

void BrainImpl::onTick()
{
  reportRemainingTime();
  reportCurrentAction();
}

void BrainImpl::reportCurrentAction()
{
  std::string action;
  if (currentMainState() != MainState::kIdle && work_action_ != nullptr)
    action = work_action_->currentActionName();

  if (action == last_reported_action_)
    return;

  last_reported_action_ = action;
  parent_.on_Brain_currentActionChanged(action);
}

uint32_t BrainImpl::getRemainingSecs() const
{
  if (work_action_ == nullptr)
    return 0;
  return work_action_->remainingSecs();
}

void BrainImpl::reportRemainingTime()
{
  const uint32_t secs = getRemainingSecs();
  const uint32_t minutes = (secs + 59) / 60;

  if (minutes == last_reported_minutes_)
    return;

  last_reported_minutes_ = minutes;
  parent_.on_Brain_remainingTimeChanged(secs);
}

void BrainImpl::reportWorkState()
{
  parent_.on_Brain_workStateChanged(workState());
}

}
}