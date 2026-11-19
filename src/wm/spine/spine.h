/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SPINE_H
#define WASHING_MACHINE_SPINE_H

#include <cstdint>

#include "common/types.h"

namespace hevake {
namespace washing_machine {

//! 电机转速
enum class MotorSpeed {
  kStop,  //!< 停止
  kSlow,  //!< 慢速（清洗）
  kFast,  //!< 快速（脱水）
};

//! 电机转向
enum class MotorDirection {
  kForward,  //!< 正转
  kReverse,  //!< 反转
};

//! 阀门状态
enum class Valve {
  kOpen,   //!< 打开
  kClose,  //!< 关闭
};

//! 脊柱模块：洗衣机的执行与感知机构
class Spine {
 public:  //! 感知
  virtual int waterLevel() const = 0;           //!< 水位检测传感器：0(空)~5 档
  virtual bool isDrumRotating() const = 0;      //!< 滚筒旋转传感器
  virtual bool isInletValveOpen() const = 0;
  virtual bool isDrainValveOpen() const = 0;
  virtual MotorSpeed motorSpeed() const = 0;
  virtual MotorDirection motorDirection() const = 0;

  //! 执行
  virtual void setInletValve(Valve state) = 0;
  virtual void setDrainValve(Valve state) = 0;
  virtual void startMotor(MotorSpeed speed, MotorDirection direction) = 0;
  virtual void stopMotor() = 0;

  //! 电源模式：休眠时电机、阀门、传感器均停止工作
  virtual void setPowerMode(PowerMode mode) = 0;
  virtual PowerMode powerMode() const = 0;

  //! 仿真时钟与估算
  virtual uint64_t simTimeMs() const = 0;   //!< 仿真时间（毫秒）
  virtual uint32_t tickMs() const = 0;      //!< 仿真步进（真实毫秒）
  virtual int timeScale() const = 0;        //!< 仿真倍速：1 真实秒 = timeScale 仿真秒
  virtual uint32_t estimateFillSecs(int levels) const = 0;
  virtual uint32_t estimateDrainSecs(int levels) const = 0;

 public:  //! 上报的接口
  class Parent {
   public:
    virtual void on_Spine_waterLevelChanged(int level) = 0;
    virtual void on_Spine_drumRotationChanged(bool is_rotating) = 0;
  };
};

}
}

#endif //WASHING_MACHINE_SPINE_H