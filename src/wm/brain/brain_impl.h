/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_BRAIN_IMPL_H
#define WASHING_MACHINE_BRAIN_IMPL_H

#include <cstdint>
#include <functional>

#include <tbox/flow/state_machine.h>
#include <tbox/flow/action.h>
#include <tbox/flow/event_publisher_impl.h>
#include <tbox/flow/event_subscriber.h>
#include <tbox/event/timer_event.h>

#include "brain.h"
#include "brain_context.h"
#include "common/fault_code.h"
#include "sub_module.h"
#include "event_id.h"
#include "sm_funcs.h"

namespace hevake {
namespace washing_machine {

class WashProgramAction;

//! 工作调度模块
//! 顶层主状态机：空闲中 / 工作中 / 暂停中
//! 工作流程由 WashProgramAction 及各个步骤 Action 完成
class BrainImpl : public SubModule,
                  public Brain,
                  public BrainContext,
                  public tbox::flow::EventSubscriber
{
 public:
  explicit BrainImpl(AppContext &app_ctx, Brain::Parent &parent);
  virtual ~BrainImpl();

 protected:
  virtual bool onInit(const tbox::Json &js) override;
  virtual bool onStart() override;
  virtual void onStop() override;
  virtual void toJson(tbox::Json &js) const override;

  virtual void onStartPausePressed() override;
  virtual void onStopPressed() override;
  virtual void onPowerPressed() override;
  virtual void onUserActivity() override;
  virtual void onLidStatusChanged(bool is_open) override;
  virtual WorkState workState() const override;
  virtual void onWaterLevelChanged(int level) override;
  virtual void onDrumRotationChanged(bool is_rotating) override;

 protected:
  //! BrainContext
  virtual tbox::main::Context& tbox_ctx() override { return ctx(); }
  virtual AppContext& app_ctx() override { return app_ctx_; }
  virtual Recorder& recorder() override { return app_ctx_.recorder(); }
  virtual Spine& spine() override { return app_ctx_.spine(); }
  virtual Hmi& hmi() override { return app_ctx_.hmi(); }
  virtual const Config& config() const override { return app_ctx_.config(); }

  void initSm();
  void initSmFuncs(SmChecks &sm_checks, SmActions &sm_actions, SmHandlers &sm_handlers);
  void initShell();

  virtual void publishEvent(EventId event_id, const void *extra_data = nullptr) override;
  virtual tbox::flow::EventPublisher& event_publisher() override { return event_publisher_; }
  virtual bool onEvent(tbox::flow::Event event) override;
  MainState currentMainState() const;

  void startWork();
  void pauseWork();
  void resumeWork();
  void stopWork();
  void enterIdle();
  void exitIdle();
  void enterSleep();
  void wakeUp();

  void onMainStateChanged(MainState from, MainState to);

  void startIdleSleepTimer();
  void stopIdleSleepTimer();

  void onWorkActionFinished(bool is_succ,
                            const tbox::flow::Action::Reason &reason,
                            const tbox::flow::Action::Trace &trace);
  void onWorkActionBlocked(const tbox::flow::Action::Reason &reason,
                           const tbox::flow::Action::Trace &trace);

  void raiseFault(FaultCode code);
  void checkFaultAutoClear();

  void onTick();
  void reportRemainingTime();
  void reportCurrentAction();
  void reportWorkState();
  uint32_t getRemainingSecs() const;

 private:
  Brain::Parent &parent_;

  TboxSM main_sm_;
  tbox::flow::EventPublisherImpl event_publisher_;  //!< 向动作广播事件的总线
  tbox::event::TimerEvent *tick_timer_ = nullptr;
  tbox::event::TimerEvent *idle_sleep_timer_ = nullptr;

  WashProgramAction *work_action_ = nullptr;

  PowerMode power_mode_ = PowerMode::kSleep;

  FaultCode active_fault_ = FaultCode::kNone;
  int fault_water_level_ = 0;
  bool is_lid_open_ = false;  //!< 由 HMI 上报维护的机盖状态

  WashMode last_mode_ = WashMode::kNormal;
  bool last_work_succ_ = false;
  uint32_t last_reported_minutes_ = 0xFFFFFFFF;
  std::string last_reported_action_;
};

}
}

#endif //WASHING_MACHINE_BRAIN_IMPL_H