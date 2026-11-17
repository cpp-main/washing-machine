/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "wash_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>
#include <tbox/flow/actions/repeat_action.h>
#include <tbox/flow/actions/sequence_action.h>

#include "motor_action.h"

namespace hevake {
namespace washing_machine {

WashAction::WashAction(BrainContext &brain_ctx, uint32_t duration_sec)
  : StepAction(brain_ctx, "Wash", "揉洗动作", duration_sec)
{
  auto &loop = *brain_ctx.tbox_ctx().loop();
  const auto &cfg = brain_ctx.config();

  auto seq = new tbox::flow::SequenceAction(loop, tbox::flow::SequenceAction::Mode::kAnyFail);
  seq->addChild(new MotorAction(brain_ctx, MotorSpeed::kSlow, MotorDirection::kForward,
                                cfg.wash_reverse_secs));
  seq->addChild(new MotorAction(brain_ctx, MotorSpeed::kSlow, MotorDirection::kReverse,
                                cfg.wash_reverse_secs));

  motor_cycle_ = new tbox::flow::RepeatAction(loop);
  motor_cycle_->setMode(tbox::flow::RepeatAction::Mode::kBreakFail);
  motor_cycle_->setChild(seq);
  motor_cycle_->setBlockCallback(
    [this](const Reason &reason, const Trace &trace) {
      block(reason, trace);
    });
}

WashAction::~WashAction()
{
  CHECK_DELETE_RESET_OBJ(motor_cycle_);
}

void WashAction::startDevices()
{
  auto &spine = brain_ctx_.spine();
  spine.setInletValve(Valve::kClose);
  spine.setDrainValve(Valve::kClose);

  motor_cycle_->reset();
  motor_cycle_->start();
  LogDbg("[BRAIN][WASH] Starting wash for %u seconds", planned_secs_);
}

void WashAction::stopDevices()
{
  if (motor_cycle_ != nullptr)
    motor_cycle_->forceStop();
}

}
}