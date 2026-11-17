/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_MOTOR_ACTION_H
#define WASHING_MACHINE_MOTOR_ACTION_H

#include "step_action.h"

namespace hevake {
namespace washing_machine {

//! 电机动作：按指定速度、方向转动指定时长
//! 被停止、暂停或阻塞时立即停止电机
//! 订阅机盖与滚筒旋转事件，异常时立即上报故障
class MotorAction : public StepAction {
 public:
  MotorAction(BrainContext &brain_ctx, MotorSpeed speed, MotorDirection direction,
              uint32_t duration_sec);
  virtual ~MotorAction();

  virtual const char* actionName() const override { return "Motor"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;
  virtual bool onEvent(tbox::flow::Event event) override;

 private:
  void restartCheckTimer();
  void onCheckTimeout();
  void blockWithFault(FaultCode code);

 private:
  MotorSpeed speed_;
  MotorDirection direction_;
  tbox::event::TimerEvent *check_timer_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_MOTOR_ACTION_H
