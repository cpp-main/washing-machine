/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "display_name.h"

namespace hevake {
namespace washing_machine {

const char* DisplayName(WashMode mode)
{
  switch (mode) {
    case WashMode::kNormal: return "正常洗";
    case WashMode::kQuick:  return "快洗";
    case WashMode::kSpin:   return "脱水";
  }
  return "未知";
}

const char* DisplayName(WorkState state)
{
  switch (state) {
    case WorkState::kIdle:    return "空闲中";
    case WorkState::kRunning: return "工作中";
    case WorkState::kPaused:  return "暂停中";
  }
  return "未知";
}

const char* DisplayName(FaultCode code)
{
  switch (code) {
    case FaultCode::kNone:         return "无故障";
    case FaultCode::kLidOpen:      return "盖子未合上";
    case FaultCode::kInletBlocked: return "进水堵塞";
    case FaultCode::kDrainBlocked: return "排水堵塞";
    case FaultCode::kMotorFault:   return "电机故障";
  }
  return "未知故障";
}

const char* DisplayName(PowerMode mode)
{
  switch (mode) {
    case PowerMode::kWork:  return "工作模式";
    case PowerMode::kSleep: return "休眠模式";
  }
  return "未知";
}

const char* DisplayName(const std::string &action)
{
  if (action == "Fill")
    return "加水";
  if (action == "Drain")
    return "排水";
  if (action == "Soak")
    return "浸泡";
  if (action == "Wash")
    return "揉搓";
  if (action == "Spin")
    return "脱水";
  return "未知";
}

}
}