#include "types.h"

namespace hevake {
namespace washing_machine {

const char* ToString(WashMode mode)
{
  switch (mode) {
    case WashMode::kNormal: return "Normal";
    case WashMode::kQuick:  return "Quick";
    case WashMode::kSpin:   return "Spin";
  }
  return "Unknown";
}

const char* ToString(WorkState state)
{
  switch (state) {
    case WorkState::kIdle:    return "Idle";
    case WorkState::kRunning: return "Working";
    case WorkState::kPaused:  return "Paused";
  }
  return "Unknown";
}

const char* ToString(PowerMode mode)
{
  switch (mode) {
    case PowerMode::kWork:  return "Work";
    case PowerMode::kSleep: return "Sleep";
  }
  return "Unknown";
}

bool StringToWashMode(const std::string &text, WashMode &mode)
{
  if (text == "Normal") { mode = WashMode::kNormal; return true; }
  if (text == "Quick")  { mode = WashMode::kQuick;  return true; }
  if (text == "Spin")   { mode = WashMode::kSpin;   return true; }
  return false;
}

}
}