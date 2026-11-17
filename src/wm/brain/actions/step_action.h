/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_STEP_ACTION_H
#define WASHING_MACHINE_STEP_ACTION_H

#include <cstdint>
#include <functional>

#include <tbox/event/timer_event.h>

#include "../event_action.h"

namespace hevake {
namespace washing_machine {

//! 洗衣程序中一个步骤动作的基类
//! 负责维护仿真计时、暂停/恢复与执行机构收尾
//! 步骤时长使用一次性定时器，不再周期性轮询仿真状态
class StepAction : public EventAction {
 public:
  StepAction(BrainContext &brain_ctx, const std::string &type, const std::string &record_name,
             uint32_t planned_secs);
  virtual ~StepAction();

  virtual uint32_t remainingSecs() const override;
  uint32_t plannedSecs() const { return planned_secs_; }

  //! 当前动作的显示名称，例如：加水、排水、浸泡、揉搓、脱水
  virtual const char* actionName() const = 0;

  //! 本步骤开始时由洗衣程序设置，用于更新“当前步骤”
  std::function<void()> on_started;

 protected:
  virtual void onStart() override;
  virtual void onForcePause() override;
  virtual void onRequestPause() override;
  virtual void onResume() override;
  virtual void onForceStop() override;
  virtual void onRequestStop() override;
  virtual void onBlock(const Reason &reason, const Trace &trace) override;
  virtual void onFinished(bool is_succ, const Reason &reason, const Trace &trace) override;
  virtual void onFinal() override;

  //! 派生类实现：打开/关闭执行机构
  virtual void startDevices() = 0;
  virtual void stopDevices() = 0;

  uint64_t simNowMs() const;

  //! 将仿真时长换算成真实定时器时长
  uint32_t simMsToRealMs(uint64_t sim_ms) const;

 protected:
  tbox::event::TimerEvent *duration_timer_ = nullptr;
  uint32_t planned_secs_ = 0;
  uint64_t remaining_ms_ = 0;

 private:
  void startDurationTimer();
  void stopDurationTimer();
  void captureRemaining();
  uint64_t remainingSimMs() const;
  void onDurationTimeout();

 private:
  uint64_t end_sim_ms_ = 0;
};

}
}

#endif //WASHING_MACHINE_STEP_ACTION_H
