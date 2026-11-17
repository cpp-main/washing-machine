/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "brain_impl.h"

#include <tbox/base/log.h>

#include "common/display_name.h"

namespace hevake {
namespace washing_machine {

bool BrainImpl::onEvent(tbox::flow::Event event)
{
  const auto event_id = static_cast<EventId>(event.id);
  if (event_id == EventId::kWaterLevelChanged ||
      event_id == EventId::kLidStatusChanged) {
    checkFaultAutoClear();
  }

  //! 传感器事件是广播事件，Brain 处理后仍允许其它订阅者接收
  return false;
}

void BrainImpl::onWaterLevelChanged(int level)
{
  publishEvent(EventId::kWaterLevelChanged, &level);
}

void BrainImpl::onDrumRotationChanged(bool is_rotating)
{
  publishEvent(EventId::kDrumRotationChanged, &is_rotating);
}

void BrainImpl::onLidStatusChanged(bool is_open)
{
  if (is_lid_open_ == is_open)
    return;

  is_lid_open_ = is_open;
  LogInfo("[BRAIN] Lid status event received: %s", is_open ? "open" : "closed");
  publishEvent(EventId::kLidStatusChanged, &is_lid_open_);
}

void BrainImpl::onStartPausePressed()
{
  if (!main_sm_.isRunning())
    return;

  switch (currentMainState()) {
    case MainState::kIdle:
      publishEvent(EventId::kStartPressed);
      break;

    case MainState::kWorking:
      publishEvent(EventId::kPausePressed);
      break;

    case MainState::kPaused:
      if (active_fault_ != FaultCode::kNone && active_fault_ != FaultCode::kMotorFault) {
        LogWarn("[BRAIN] Fault %02d (%s) is not cleared, cannot resume",
                static_cast<int>(active_fault_), ToString(active_fault_));
        app_ctx_.recorder().warn(std::string("故障未解除，按键无效：") + DisplayName(active_fault_));
        return;
      }
      publishEvent(EventId::kResumePressed);
      break;
  }
}

void BrainImpl::onStopPressed()
{
  if (!main_sm_.isRunning())
    return;

  if (currentMainState() == MainState::kIdle) {
    LogDbg("[BRAIN] Already idle, stop ignored");
    return;
  }

  publishEvent(EventId::kStopPressed);
}

void BrainImpl::onPowerPressed()
{
  if (!main_sm_.isRunning())
    return;

  switch (currentMainState()) {
    case MainState::kIdle:
      LogImportant("[BRAIN] Power key pressed: entering sleep");
      publishEvent(EventId::kSleepRequested);
      break;
    case MainState::kSleeping:
      LogImportant("[BRAIN] Power key pressed: waking up");
      publishEvent(EventId::kPowerPressed);
      break;
    default:
      LogWarn("[BRAIN] Power key ignored in state: %s",
              ToString(currentMainState()));
      app_ctx_.recorder().warn("运行中按下电源键，已忽略");
      break;
  }
}

void BrainImpl::onUserActivity()
{
  if (currentMainState() == MainState::kIdle && power_mode_ == PowerMode::kWork) {
    LogDbg("[BRAIN] User activity, reset idle sleep timer");
    startIdleSleepTimer();
  }
}

}
}