/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "step_action.h"

#include <tbox/base/defines.h>

namespace hevake {
namespace washing_machine {

StepAction::StepAction(BrainContext &brain_ctx, const std::string &type, const std::string &record_name,
                       uint32_t planned_secs)
  : EventAction(brain_ctx, type, record_name)
  , planned_secs_(planned_secs)
  , remaining_ms_(static_cast<uint64_t>(planned_secs) * 1000)
{
  duration_timer_ = brain_ctx_.tbox_ctx().loop()->newTimerEvent(type + "_duration");
  duration_timer_->setCallback([this] { onDurationTimeout(); });
}

StepAction::~StepAction()
{
  CHECK_DELETE_RESET_OBJ(duration_timer_);
}

uint32_t StepAction::remainingSecs() const
{
  return static_cast<uint32_t>((remainingSimMs() + 999) / 1000);
}

void StepAction::onStart()
{
  EventAction::onStart();

  remaining_ms_ = static_cast<uint64_t>(planned_secs_) * 1000;
  end_sim_ms_ = 0;

  if (on_started)
    on_started();

  startDevices();
  if (state() == State::kRunning)
    startDurationTimer();
}

void StepAction::onForcePause()
{
  stopDurationTimer();
  captureRemaining();
  stopDevices();
  EventAction::onForcePause();
}

void StepAction::onRequestPause()
{
  stopDurationTimer();
  captureRemaining();
  stopDevices();
  EventAction::onRequestPause();
  confirmPaused();
}

void StepAction::onResume()
{
  EventAction::onResume();

  startDevices();
  if (state() == State::kRunning)
    startDurationTimer();
}

void StepAction::onForceStop()
{
  stopDurationTimer();
  captureRemaining();
  stopDevices();
  EventAction::onForceStop();
}

void StepAction::onRequestStop()
{
  stopDurationTimer();
  captureRemaining();
  stopDevices();
  EventAction::onRequestStop();
  confirmStopped();
}

void StepAction::onBlock(const Reason &reason, const Trace &trace)
{
  stopDurationTimer();
  captureRemaining();
  stopDevices();
  EventAction::onBlock(reason, trace);
}

void StepAction::onFinished(bool is_succ, const Reason &reason, const Trace &trace)
{
  stopDurationTimer();
  remaining_ms_ = 0;
  end_sim_ms_ = 0;
  stopDevices();
  EventAction::onFinished(is_succ, reason, trace);
}

void StepAction::onFinal()
{
  stopDurationTimer();
  stopDevices();
  EventAction::onFinal();
}

uint64_t StepAction::simNowMs() const
{
  return brain_ctx_.spine().simTimeMs();
}

uint32_t StepAction::simMsToRealMs(uint64_t sim_ms) const
{
  int scale = brain_ctx_.spine().timeScale();
  if (scale < 1)
    scale = 1;

  const uint64_t real_ms = (sim_ms + scale - 1) / scale;
  return static_cast<uint32_t>(real_ms < 1 ? 1 : real_ms);
}

void StepAction::startDurationTimer()
{
  if (remaining_ms_ == 0)
    return;

  end_sim_ms_ = simNowMs() + remaining_ms_;
  duration_timer_->initialize(std::chrono::milliseconds(simMsToRealMs(remaining_ms_)),
                              tbox::event::Event::Mode::kOneshot);
  duration_timer_->enable();
}

void StepAction::stopDurationTimer()
{
  duration_timer_->disable();
}

void StepAction::captureRemaining()
{
  if (end_sim_ms_ == 0)
    return;

  const uint64_t now = simNowMs();
  remaining_ms_ = now < end_sim_ms_ ? end_sim_ms_ - now : 0;
  end_sim_ms_ = 0;
}

uint64_t StepAction::remainingSimMs() const
{
  if (end_sim_ms_ == 0)
    return remaining_ms_;

  const uint64_t now = simNowMs();
  return now < end_sim_ms_ ? end_sim_ms_ - now : 0;
}

void StepAction::onDurationTimeout()
{
  if (state() != State::kRunning)
    return;

  remaining_ms_ = 0;
  end_sim_ms_ = 0;
  finish(true);
}

}
}
