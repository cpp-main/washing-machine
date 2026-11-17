/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_COMMON_DISPLAY_NAME_H
#define WASHING_MACHINE_COMMON_DISPLAY_NAME_H

#include <string>

#include "types.h"
#include "fault_code.h"

namespace hevake {
namespace washing_machine {

//! 交互显示与 recorder 使用的中文名称
//! 业务逻辑与协议数值统一使用英文 ToString()
const char* DisplayName(WashMode mode);
const char* DisplayName(WorkState state);
const char* DisplayName(FaultCode code);
const char* DisplayName(PowerMode mode);
const char* DisplayName(const std::string &action);

}
}

#endif //WASHING_MACHINE_COMMON_DISPLAY_NAME_H