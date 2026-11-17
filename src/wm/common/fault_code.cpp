#include "fault_code.h"

namespace hevake {
namespace washing_machine {

const char* ToString(FaultCode code)
{
  switch (code) {
    case FaultCode::kNone:         return "None";
    case FaultCode::kLidOpen:      return "LidOpen";
    case FaultCode::kInletBlocked: return "InletBlocked";
    case FaultCode::kDrainBlocked: return "DrainBlocked";
    case FaultCode::kMotorFault:   return "MotorFault";
  }
  return "Unknown";
}

}
}