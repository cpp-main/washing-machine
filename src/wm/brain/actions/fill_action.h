/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_FILL_ACTION_H
#define WASHING_MACHINE_FILL_ACTION_H

#include "step_action.h"

namespace hevake {
namespace washing_machine {

//! 进水动作：打开进水阀，直到水位达到目标档位
//! 订阅水位变化事件；若超过指定时长水位仍未上升则上报进水堵塞
class FillAction : public StepAction {
 public:
  FillAction(BrainContext &brain_ctx, int target_level);
  virtual ~FillAction();

  virtual uint32_t remainingSecs() const override;
  virtual const char* actionName() const override { return "Fill"; }

 protected:
  virtual void startDevices() override;
  virtual void stopDevices() override;
  virtual bool onEvent(tbox::flow::Event event) override;

 private:
  void restartStallTimer();
  void onStallTimeout();

 private:
  int target_level_;
  int watch_level_ = 0;
  tbox::event::TimerEvent *stall_timer_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_FILL_ACTION_H
