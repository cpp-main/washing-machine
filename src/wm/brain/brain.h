/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_BRAIN_H
#define WASHING_MACHINE_BRAIN_H

#include <cstdint>
#include <string>

#include "common/types.h"

namespace hevake {
namespace washing_machine {

//! 工作调度模块
class Brain {
 public:  //! 提供的接口
  virtual void onStartPausePressed() = 0;
  virtual void onStopPressed() = 0;
  virtual void onPowerPressed() = 0;
  virtual void onUserActivity() = 0;
  virtual void onLidStatusChanged(bool is_open) = 0;
  virtual WorkState workState() const = 0;

  //! 传感器上报：由 brain 统一转换为内部事件并广播给动作
  virtual void onWaterLevelChanged(int level) = 0;
  virtual void onDrumRotationChanged(bool is_rotating) = 0;

 public:  //! 上报的接口
  class Parent {
   public:
    virtual void on_Brain_workStateChanged(WorkState state) = 0;
    virtual void on_Brain_remainingTimeChanged(uint32_t remaining_secs) = 0;
    virtual void on_Brain_currentActionChanged(const std::string &action) = 0;
    virtual void on_Brain_powerModeChanged(PowerMode mode) = 0;
    virtual void on_Brain_workFinished(WashMode mode) = 0;
  };
};

}
}

#endif //WASHING_MACHINE_BRAIN_H