/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_HMI_H
#define WASHING_MACHINE_HMI_H

#include <cstdint>

#include "common/types.h"
#include "common/fault_code.h"

namespace hevake {
namespace washing_machine {

//! 人机交互模块
class Hmi {
 public:  //! 提供的接口
  virtual int waterLevel() const = 0;      //!< 当前选择的水位档位（1~5）
  virtual WashMode washMode() const = 0;   //!< 当前选择的洗衣模式
  virtual bool isLidOpen() const = 0;      //!< 开盖检测传感器

  virtual void onWorkStateChanged(WorkState state) = 0;
  virtual void onRemainingTimeChanged(uint32_t remaining_secs) = 0;
  virtual void onCurrentActionChanged(const std::string &action) = 0;
  virtual void onFaultChanged(FaultCode code) = 0;
  virtual void onPowerModeChanged(PowerMode mode) = 0;
  virtual void onWorkFinished() = 0;

 public:  //! 上报的接口
  class Parent {
   public:
    virtual void on_Hmi_startPausePressed() = 0;
    virtual void on_Hmi_stopPressed() = 0;
    virtual void on_Hmi_powerPressed() = 0;
    virtual void on_Hmi_userActivity() = 0;
    virtual void on_Hmi_lidStatusChanged(bool is_open) = 0;
  };
};

}
}

#endif //WASHING_MACHINE_HMI_H