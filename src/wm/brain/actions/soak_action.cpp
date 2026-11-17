/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "soak_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>
#include <tbox/flow/actions/sequence_action.h>

#include "motor_action.h"

namespace hevake {
namespace washing_machine {

SoakAction::SoakAction(BrainContext &brain_ctx, uint32_t duration_sec)
  : StepAction(brain_ctx, "Soak", "浸泡动作", duration_sec)
{
  auto &loop = *brain_ctx.tbox_ctx().loop();
  const auto &cfg = brain_ctx.config();

  stir_cycle_ = new tbox::flow::SequenceAction(loop, tbox::flow::SequenceAction::Mode::kAnyFail);
  stir_cycle_->set_label("soak_stir");
  stir_cycle_->addChild(new MotorAction(brain_ctx, MotorSpeed::kSlow, MotorDirection::kForward,
                                        cfg.soak_stir_duration_secs));
  stir_cycle_->addChild(new MotorAction(brain_ctx, MotorSpeed::kSlow, MotorDirection::kReverse,
                                        cfg.soak_stir_duration_secs));
  stir_cycle_->setBlockCallback(
    [this](const Reason &reason, const Trace &trace) {
      block(reason, trace);
    });

  stir_timer_ = loop.newTimerEvent("Soak_stir");
  stir_timer_->setCallback([this] { onStirTimer(); });
}

SoakAction::~SoakAction()
{
  CHECK_DELETE_RESET_OBJ(stir_cycle_);
  CHECK_DELETE_RESET_OBJ(stir_timer_);
}

void SoakAction::startDevices()
{
  auto &spine = brain_ctx_.spine();
  spine.setInletValve(Valve::kClose);
  spine.setDrainValve(Valve::kClose);
  spine.stopMotor();

  LogDbg("[BRAIN][SOAK] Starting soak for %u seconds", planned_secs_);

  //! 开始时先搅动一次，之后由定时器每分钟触发一次
  startStirCycle();

  const int interval_secs = brain_ctx_.config().soak_stir_interval_secs;
  stir_timer_->initialize(
    std::chrono::milliseconds(simMsToRealMs(static_cast<uint64_t>(interval_secs) * 1000)),
    tbox::event::Event::Mode::kPersist);
  stir_timer_->enable();
}

void SoakAction::stopDevices()
{
  if (stir_timer_ != nullptr)
    stir_timer_->disable();

  if (stir_cycle_ != nullptr)
    stir_cycle_->forceStop();
}

void SoakAction::startStirCycle()
{
  if (stir_cycle_ == nullptr || stir_cycle_->isUnderway())
    return;

  LogDbg("[BRAIN][SOAK] Stir: slow forward/backward for %d seconds",
         brain_ctx_.config().soak_stir_duration_secs);
  stir_cycle_->reset();
  stir_cycle_->start();
}

void SoakAction::onStirTimer()
{
  if (state() != State::kRunning)
    return;
  startStirCycle();
}

}
}