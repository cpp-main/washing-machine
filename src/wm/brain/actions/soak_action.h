/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SOAK_ACTION_H
#define WASHING_MACHINE_SOAK_ACTION_H

#include <tbox/event/timer_event.h>

#include "step_action.h"

namespace tbox {
namespace flow {
class SequenceAction;
}
}

namespace hevake {
namespace washing_machine {

//! 浸泡动作：电机与阀门均不动作，静置指定时长。
//! 开始时先做一次慢速正转/反转搅动，之后每隔 1 分钟（仿真时间）重复一次。
class SoakAction : public StepAction {
 public:
  SoakAction(BrainContext &brain_ctx, uint32_t duration_sec);
  virtual ~SoakAction();

  virtual const char* actionName() const override { return "Soak"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;

 private:
  void startStirCycle();
  void onStirTimer();

 private:
  tbox::event::TimerEvent *stir_timer_ = nullptr;
  tbox::flow::SequenceAction *stir_cycle_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_SOAK_ACTION_H