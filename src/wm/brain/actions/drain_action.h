/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_DRAIN_ACTION_H
#define WASHING_MACHINE_DRAIN_ACTION_H

#include "step_action.h"

namespace hevake {
namespace washing_machine {

//! 排水动作：打开排水阀，直到水位降到 0 档
//! 订阅水位变化事件；若超过指定时长水位仍未下降则上报排水堵塞
class DrainAction : public StepAction {
 public:
  explicit DrainAction(BrainContext &brain_ctx);
  virtual ~DrainAction();

  virtual uint32_t remainingSecs() const override;
  virtual const char* actionName() const override { return "Drain"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;
  virtual bool onEvent(tbox::flow::Event event) override;

 private:
  void restartStallTimer();
  void onStallTimeout();

 private:
  int watch_level_ = 0;
  tbox::event::TimerEvent *stall_timer_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_DRAIN_ACTION_H
