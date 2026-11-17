#include "event_id.h"

namespace hevake {
namespace washing_machine {

const char* ToString(MainState state)
{
  switch (state) {
    case MainState::kIdle:    return "Idle";
    case MainState::kWorking: return "Working";
    case MainState::kPaused:  return "Paused";
    case MainState::kSleeping: return "Sleeping";
  }
  return "Unknown";
}

const char* ToString(EventId event_id)
{
  switch (event_id) {
    case EventId::kAny:           return "Any";
    case EventId::kStartPressed:  return "StartPressed";
    case EventId::kPausePressed:  return "PausePressed";
    case EventId::kResumePressed: return "ResumePressed";
    case EventId::kStopPressed:   return "StopPressed";
    case EventId::kWorkFinished:  return "WorkFinished";
    case EventId::kWorkFailed:    return "WorkFailed";
    case EventId::kWorkBlocked:   return "WorkBlocked";
    case EventId::kLidStatusChanged: return "LidStatusChanged";
    case EventId::kSleepRequested: return "SleepRequested";
    case EventId::kPowerPressed:   return "PowerPressed";
    case EventId::kWaterLevelChanged:   return "WaterLevelChanged";
    case EventId::kDrumRotationChanged: return "DrumRotationChanged";
  }
  return "Unknown";
}

}
}