/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "motor_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>

#include "common/fault_code.h"

namespace hevake {
namespace washing_machine {

MotorAction::MotorAction(BrainContext &brain_ctx, MotorSpeed speed, MotorDirection direction,
                         uint32_t duration_sec)
  : StepAction(brain_ctx, "Motor", "电机动作", duration_sec)
  , speed_(speed)
  , direction_(direction)
{
  check_timer_ = brain_ctx_.tbox_ctx().loop()->newTimerEvent("Motor_check");
  check_timer_->setCallback([this] { onCheckTimeout(); });
}

MotorAction::~MotorAction()
{
  CHECK_DELETE_RESET_OBJ(check_timer_);
}

void MotorAction::startDevices()
{
  if (brain_ctx_.hmi().isLidOpen()) {
    blockWithFault(FaultCode::kLidOpen);
    return;
  }

  brain_ctx_.spine().startMotor(speed_, direction_);
  restartCheckTimer();
}

void MotorAction::stopDevices()
{
  if (check_timer_ != nullptr)
    check_timer_->disable();
  brain_ctx_.spine().stopMotor();
}

bool MotorAction::onEvent(tbox::flow::Event event)
{
  const auto event_id = static_cast<EventId>(event.id);

  if (event_id == EventId::kLidStatusChanged) {
    const bool is_open = event.extra != nullptr
                       ? *static_cast<const bool*>(event.extra)
                       : brain_ctx_.hmi().isLidOpen();
    if (is_open && state() == State::kRunning) {
      blockWithFault(FaultCode::kLidOpen);
      return true;
    }
    return false;
  }

  if (event_id == EventId::kDrumRotationChanged) {
    const bool is_rotating = event.extra != nullptr
                           ? *static_cast<const bool*>(event.extra)
                           : brain_ctx_.spine().isDrumRotating();
    if (!is_rotating && state() == State::kRunning) {
      blockWithFault(FaultCode::kMotorFault);
      return true;
    }
    return false;
  }

  return false;
}

void MotorAction::restartCheckTimer()
{
  const int motor_check_secs = brain_ctx_.config().motor_check_secs;
  if (motor_check_secs <= 0) {
    onCheckTimeout();
    return;
  }

  check_timer_->initialize(
    std::chrono::milliseconds(simMsToRealMs(static_cast<uint64_t>(motor_check_secs) * 1000)),
    tbox::event::Event::Mode::kOneshot);
  check_timer_->enable();
}

void MotorAction::onCheckTimeout()
{
  if (state() != State::kRunning)
    return;

  if (!brain_ctx_.spine().isDrumRotating()) {
    LogWarn("[BRAIN][MOTOR] Drum is not rotating after %d seconds",
            brain_ctx_.config().motor_check_secs);
    blockWithFault(FaultCode::kMotorFault);
  }
}

void MotorAction::blockWithFault(FaultCode code)
{
  block(Reason(static_cast<int>(code), ToString(code)));
}

}
}
