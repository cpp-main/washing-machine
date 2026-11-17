/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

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