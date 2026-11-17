/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "drain_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>

#include "common/fault_code.h"

namespace hevake {
namespace washing_machine {

DrainAction::DrainAction(BrainContext &brain_ctx)
  : StepAction(brain_ctx, "Drain", "排水动作", 0)
{
  stall_timer_ = brain_ctx_.tbox_ctx().loop()->newTimerEvent("Drain_stall");
  stall_timer_->setCallback([this] { onStallTimeout(); });
}

DrainAction::~DrainAction()
{
  CHECK_DELETE_RESET_OBJ(stall_timer_);
}

uint32_t DrainAction::remainingSecs() const
{
  return brain_ctx_.spine().estimateDrainSecs(brain_ctx_.spine().waterLevel());
}

void DrainAction::startDevices()
{
  auto &spine = brain_ctx_.spine();
  spine.setInletValve(Valve::kClose);
  spine.setDrainValve(Valve::kOpen);

  watch_level_ = spine.waterLevel();
  LogDbg("[BRAIN][DRAIN] Starting drain, level %d", watch_level_);

  if (watch_level_ <= 0) {
    LogDbg("[BRAIN][DRAIN] Drain finished");
    finish(true);
    return;
  }

  restartStallTimer();
}

void DrainAction::stopDevices()
{
  if (stall_timer_ != nullptr)
    stall_timer_->disable();
  brain_ctx_.spine().setDrainValve(Valve::kClose);
}

bool DrainAction::onEvent(tbox::flow::Event event)
{
  if (static_cast<EventId>(event.id) != EventId::kWaterLevelChanged)
    return false;

  if (state() != State::kRunning)
    return false;

  const int level = brain_ctx_.spine().waterLevel();
  if (level <= 0) {
    LogDbg("[BRAIN][DRAIN] Drain finished");
    finish(true);
    return true;
  }

  if (level < watch_level_) {
    watch_level_ = level;
    restartStallTimer();
  }

  return true;
}

void DrainAction::restartStallTimer()
{
  const int timeout_secs = brain_ctx_.config().drain_timeout_secs;
  if (timeout_secs <= 0) {
    stall_timer_->disable();
    return;
  }

  stall_timer_->initialize(
    std::chrono::milliseconds(simMsToRealMs(static_cast<uint64_t>(timeout_secs) * 1000)),
    tbox::event::Event::Mode::kOneshot);
  stall_timer_->enable();
}

void DrainAction::onStallTimeout()
{
  if (state() != State::kRunning)
    return;

  const int level = brain_ctx_.spine().waterLevel();
  if (level <= 0) {
    LogDbg("[BRAIN][DRAIN] Drain finished");
    finish(true);
    return;
  }

  if (level < watch_level_) {
    watch_level_ = level;
    restartStallTimer();
    return;
  }

  LogWarn("[BRAIN][DRAIN] Drain blocked, water level stays at %d", level);
  block(Reason(static_cast<int>(FaultCode::kDrainBlocked),
               ToString(FaultCode::kDrainBlocked)));
}

}
}
