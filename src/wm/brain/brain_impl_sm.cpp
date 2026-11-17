/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "brain_impl.h"

#include <tbox/base/log.h>

#include "actions/wash_program_action.h"
#include "common/display_name.h"

namespace hevake {
namespace washing_machine {

namespace {
const char* MainStateDisplayName(MainState state)
{
  switch (state) {
    case MainState::kIdle:    return DisplayName(WorkState::kIdle);
    case MainState::kWorking: return DisplayName(WorkState::kRunning);
    case MainState::kPaused:  return DisplayName(WorkState::kPaused);
    case MainState::kSleeping: return DisplayName(PowerMode::kSleep);
  }
  return "未知";
}

}

void BrainImpl::initSm()
{
  main_sm_.setName("Main");

  SmChecks sm_checks;
  SmActions sm_actions;
  SmHandlers sm_handlers;
  initSmFuncs(sm_checks, sm_actions, sm_handlers);

  main_sm_.newState(MainState::kIdle, sm_actions.enter_idle, sm_actions.exit_idle, "Idle");
  main_sm_.newState(MainState::kWorking, sm_actions.enter_working, nullptr, "Working");
  main_sm_.newState(MainState::kPaused, sm_actions.enter_paused, nullptr, "Paused");
  main_sm_.newState(MainState::kSleeping, sm_actions.enter_sleep, nullptr, "Sleeping");
  main_sm_.setInitState(MainState::kSleeping);

  main_sm_.addRoute(MainState::kIdle, EventId::kStartPressed,
                    MainState::kWorking, nullptr, sm_actions.start_work, "Start");
  main_sm_.addRoute(MainState::kIdle, EventId::kSleepRequested,
                    MainState::kSleeping, nullptr, nullptr, "Sleep");

  main_sm_.addRoute(MainState::kSleeping, EventId::kPowerPressed,
                    MainState::kIdle, nullptr, sm_actions.wake_up, "WakeUp");

  main_sm_.addRoute(MainState::kWorking, EventId::kPausePressed,
                    MainState::kPaused, nullptr, sm_actions.pause_work, "Pause");
  main_sm_.addRoute(MainState::kWorking, EventId::kStopPressed,
                    MainState::kIdle, nullptr, sm_actions.stop_work, "Stop");
  main_sm_.addRoute(MainState::kWorking, EventId::kWorkBlocked,
                    MainState::kPaused, nullptr, sm_actions.work_blocked, "Blocked");
  main_sm_.addRoute(MainState::kWorking, EventId::kWorkFinished,
                    MainState::kIdle, nullptr, sm_actions.work_finished, "Finished");
  main_sm_.addRoute(MainState::kWorking, EventId::kWorkFailed,
                    MainState::kIdle, nullptr, sm_actions.work_failed, "Failed");

  main_sm_.addRoute(MainState::kPaused, EventId::kResumePressed,
                    MainState::kWorking, sm_checks.is_can_resume, sm_actions.resume_work, "Resume");
  main_sm_.addRoute(MainState::kPaused, EventId::kStopPressed,
                    MainState::kIdle, nullptr, sm_actions.stop_work, "Stop");

  main_sm_.addEvent(MainState::kWorking, EventId::kLidStatusChanged,
                    sm_handlers.on_lid_changed_working);
  main_sm_.addEvent(MainState::kPaused, EventId::kLidStatusChanged,
                    sm_handlers.on_lid_changed_paused);

  main_sm_.setStateChangedCallback(
    [this](TboxSM::StateID from, TboxSM::StateID to, TboxEvent event) {
      LogDbg("[BRAIN] Main state machine: %s --(%s)-> %s",
              ToString(static_cast<MainState>(from)),
              ToString(static_cast<EventId>(event.id)),
              ToString(static_cast<MainState>(to)));
      app_ctx_.recorder().info(std::string("主状态机：") +
          MainStateDisplayName(static_cast<MainState>(from)) + " -> " +
          MainStateDisplayName(static_cast<MainState>(to)));

      onMainStateChanged(static_cast<MainState>(from), static_cast<MainState>(to));
    });
}

void BrainImpl::initSmFuncs(SmChecks &sm_checks, SmActions &sm_actions, SmHandlers &sm_handlers)
{
  sm_checks.is_can_resume = [this](TboxEvent) {
    if (active_fault_ == FaultCode::kNone || active_fault_ == FaultCode::kMotorFault)
      return true;

    LogWarn("[BRAIN] Fault %02d (%s) is not cleared, cannot resume",
            static_cast<int>(active_fault_), ToString(active_fault_));
    app_ctx_.recorder().warn(std::string("故障未解除，无法继续：") + DisplayName(active_fault_));
    return false;
  };

  sm_actions.enter_idle = [this](TboxEvent) { enterIdle(); };
  sm_actions.exit_idle = [this](TboxEvent) { exitIdle(); };

  sm_actions.enter_working = [this](TboxEvent) {
    LogDbg("[BRAIN] Enter working");
  };

  sm_actions.enter_paused = [this](TboxEvent) {
    LogDbg("[BRAIN] Enter paused");
  };

  sm_actions.enter_sleep = [this](TboxEvent) { enterSleep(); };
  sm_actions.wake_up = [this](TboxEvent) { wakeUp(); };

  sm_actions.start_work = [this](TboxEvent) { startWork(); };
  sm_actions.pause_work = [this](TboxEvent) { pauseWork(); };
  sm_actions.resume_work = [this](TboxEvent) { resumeWork(); };
  sm_actions.stop_work = [this](TboxEvent) { stopWork(); };

  sm_actions.work_finished = [this](TboxEvent) {
    if (last_work_succ_)
      parent_.on_Brain_workFinished(last_mode_);
  };

  sm_actions.work_failed = [this](TboxEvent) {
    LogWarn("[BRAIN] Program failed unexpectedly");
  };

  sm_actions.work_blocked = [this](TboxEvent) {
    LogNotice("[BRAIN] Program paused due to fault");
  };

  //! 工作中收到机盖打开：
  //! 仅当电机正在转动时才关注机盖；进水/浸泡/排水等其它动作忽略
  sm_handlers.on_lid_changed_working = [this](TboxEvent) -> int {
    if (!is_lid_open_)
      return -1;

    if (app_ctx_.spine().motorSpeed() == MotorSpeed::kStop) {
      LogInfo("[BRAIN] Lid opened while motor stopped, ignored");
      return -1;
    }

    LogWarn("[BRAIN] Lid opened while motor running, pausing wash program");
    app_ctx_.recorder().warn("电机运行期间机盖被打开，进入暂停中");

    if (work_action_ != nullptr)
      work_action_->forcePause();
    raiseFault(FaultCode::kLidOpen);
    return static_cast<int>(MainState::kPaused);
  };

  //! 暂停中收到机盖合上：自动消除 01 故障，仍保持暂停
  sm_handlers.on_lid_changed_paused = [this](TboxEvent) -> int {
    if (!is_lid_open_ && active_fault_ == FaultCode::kLidOpen) {
      active_fault_ = FaultCode::kNone;
      app_ctx_.solveFault(FaultCode::kLidOpen);
      LogDbg("[BRAIN] Lid closed, fault 01 auto-cleared; press start/pause to continue");
      app_ctx_.recorder().important("机盖合上，故障 01 自动消除");
      reportRemainingTime();
    }
    return -1;
  };
}

}
}
