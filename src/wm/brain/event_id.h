/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_BRAIN_EVENT_ID_H
#define WASHING_MACHINE_BRAIN_EVENT_ID_H

namespace hevake {
namespace washing_machine {

//! 主状态
enum class MainState {
  kIdle,     //!< 空闲中
  kWorking,  //!< 工作中
  kPaused,   //!< 暂停中
  kSleeping, //!< 休眠中
};

//! 主状态机与动作共享的事件
enum class EventId {
  kAny = 0,        //!< 任意事件，仅用于 addRoute/addEvent
  kStartPressed,   //!< 按下开始
  kPausePressed,   //!< 按下暂停
  kResumePressed,  //!< 按下继续
  kStopPressed,    //!< 按下停止
  kWorkFinished,   //!< 工作动作正常结束
  kWorkFailed,     //!< 工作动作失败结束
  kWorkBlocked,    //!< 工作动作因故障阻塞
  kLidStatusChanged, //!< HMI 上报的机盖状态变化（extra: const bool*）
  kSleepRequested, //!< 请求进入休眠
  kPowerPressed,   //!< 按下电源键唤醒

  //! 以下为传感器事件，由 spine 发布、动作订阅
  kWaterLevelChanged,   //!< 水位变化（extra: const int*）
  kDrumRotationChanged, //!< 滚筒旋转状态变化（extra: const bool*）
};

const char* ToString(MainState state);
const char* ToString(EventId event_id);

}
}

#endif //WASHING_MACHINE_BRAIN_EVENT_ID_H