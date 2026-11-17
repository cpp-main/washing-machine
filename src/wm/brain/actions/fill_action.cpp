/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "fill_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>

#include "common/fault_code.h"

namespace hevake {
namespace washing_machine {

FillAction::FillAction(BrainContext &brain_ctx, int target_level)
  : StepAction(brain_ctx, "Fill", "进水动作", 0)
  , target_level_(target_level)
{
  stall_timer_ = brain_ctx_.tbox_ctx().loop()->newTimerEvent("Fill_stall");
  stall_timer_->setCallback([this] { onStallTimeout(); });
}

FillAction::~FillAction()
{
  CHECK_DELETE_RESET_OBJ(stall_timer_);
}

uint32_t FillAction::remainingSecs() const
{
  int levels = target_level_ - brain_ctx_.spine().waterLevel();
  if (levels < 0)
    levels = 0;
  return brain_ctx_.spine().estimateFillSecs(levels);
}

void FillAction::startDevices()
{
  auto &spine = brain_ctx_.spine();
  spine.setDrainValve(Valve::kClose);
  spine.setInletValve(Valve::kOpen);

  watch_level_ = spine.waterLevel();
  LogDbg("[BRAIN][FILL] Starting fill, target level %d", target_level_);

  if (watch_level_ >= target_level_) {
    LogDbg("[BRAIN][FILL] Fill finished, level %d", watch_level_);
    finish(true);
    return;
  }

  restartStallTimer();
}

void FillAction::stopDevices()
{
  if (stall_timer_ != nullptr)
    stall_timer_->disable();
  brain_ctx_.spine().setInletValve(Valve::kClose);
}

bool FillAction::onEvent(tbox::flow::Event event)
{
  if (static_cast<EventId>(event.id) != EventId::kWaterLevelChanged)
    return false;

  if (state() != State::kRunning)
    return false;

  const int level = brain_ctx_.spine().waterLevel();
  if (level >= target_level_) {
    LogDbg("[BRAIN][FILL] Fill finished, level %d", level);
    finish(true);
    return true;
  }

  if (level > watch_level_) {
    watch_level_ = level;
    restartStallTimer();
  }

  return true;
}

void FillAction::restartStallTimer()
{
  const int timeout_secs = brain_ctx_.config().inlet_timeout_secs;
  if (timeout_secs <= 0) {
    stall_timer_->disable();
    return;
  }

  stall_timer_->initialize(
    std::chrono::milliseconds(simMsToRealMs(static_cast<uint64_t>(timeout_secs) * 1000)),
    tbox::event::Event::Mode::kOneshot);
  stall_timer_->enable();
}

void FillAction::onStallTimeout()
{
  if (state() != State::kRunning)
    return;

  const int level = brain_ctx_.spine().waterLevel();
  if (level >= target_level_) {
    LogDbg("[BRAIN][FILL] Fill finished, level %d", level);
    finish(true);
    return;
  }

  if (level > watch_level_) {
    watch_level_ = level;
    restartStallTimer();
    return;
  }

  LogWarn("[BRAIN][FILL] Inlet blocked, water level stays at %d", level);
  block(Reason(static_cast<int>(FaultCode::kInletBlocked),
               ToString(FaultCode::kInletBlocked)));
}

}
}
