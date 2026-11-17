/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_COMMON_FAULT_CODE_H
#define WASHING_MACHINE_COMMON_FAULT_CODE_H

namespace hevake {
namespace washing_machine {

//! 故障码
enum class FaultCode : int {
  kNone         = 0,  //!< 无故障
  kLidOpen      = 1,  //!< 01 盖子未合上
  kInletBlocked = 2,  //!< 02 进水堵塞
  kDrainBlocked = 3,  //!< 03 排水堵塞
  kMotorFault   = 4,  //!< 04 电机故障
};

const char* ToString(FaultCode code);

}
}

#endif //WASHING_MACHINE_COMMON_FAULT_CODE_H