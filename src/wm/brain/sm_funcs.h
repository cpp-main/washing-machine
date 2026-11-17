/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SM_FUNCS_H
#define WASHING_MACHINE_SM_FUNCS_H

#include <functional>

#include "brain_context.h"

namespace hevake {
namespace washing_machine {

using SmCheck = std::function<bool(TboxEvent)>;
using SmAction = std::function<void(TboxEvent)>;
using SmHandler = std::function<int(TboxEvent)>;

//! 状态机判定条件
struct SmChecks {
  SmCheck is_can_resume;  //!< 是否可以继续（无未解除的故障）
};

//! 状态机动作
struct SmActions {
  SmAction enter_idle;
  SmAction exit_idle;
  SmAction enter_working;
  SmAction enter_paused;
  SmAction enter_sleep;
  SmAction wake_up;
  SmAction start_work;
  SmAction pause_work;
  SmAction resume_work;
  SmAction stop_work;
  SmAction work_finished;
  SmAction work_failed;
  SmAction work_blocked;
};

//! 状态机事件处理
struct SmHandlers {
  SmHandler on_lid_changed_working;  //!< 工作中的机盖状态变化
  SmHandler on_lid_changed_paused;   //!< 暂停中的机盖状态变化
};

}
}

#endif //WASHING_MACHINE_SM_FUNCS_H