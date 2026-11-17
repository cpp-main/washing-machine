/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SPIN_ACTION_H
#define WASHING_MACHINE_SPIN_ACTION_H

#include "step_action.h"

namespace hevake {
namespace washing_machine {

class MotorAction;

//! 脱水动作：使用 MotorAction 驱动电机快速正转
class SpinAction : public StepAction {
 public:
  SpinAction(BrainContext &brain_ctx, uint32_t duration_sec);
  virtual ~SpinAction();

  virtual const char* actionName() const override { return "Spin"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;

 private:
  MotorAction *motor_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_SPIN_ACTION_H