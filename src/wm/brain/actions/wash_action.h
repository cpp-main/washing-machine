/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_WASH_ACTION_H
#define WASHING_MACHINE_WASH_ACTION_H

#include "step_action.h"

namespace tbox {
namespace flow {
class RepeatAction;
}
}

namespace hevake {
namespace washing_machine {

//! 揉洗动作：用 RepeatAction 交替执行正转/反转 MotorAction
class WashAction : public StepAction {
 public:
  WashAction(BrainContext &brain_ctx, uint32_t duration_sec);
  virtual ~WashAction();

  virtual const char* actionName() const override { return "Wash"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;

 private:
  tbox::flow::RepeatAction *motor_cycle_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_WASH_ACTION_H