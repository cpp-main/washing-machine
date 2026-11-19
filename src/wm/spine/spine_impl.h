/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SPINE_IMPL_H
#define WASHING_MACHINE_SPINE_IMPL_H

#include <cstdint>
#include <set>
#include <string>

#include <tbox/base/json_fwd.h>
#include <tbox/event/timer_event.h>
#include <tbox/websocket/server/ws_server.h>

#include "spine.h"
#include "sub_module.h"

namespace hevake {
namespace washing_machine {

//! 执行与感知机构实现
//! 电机、进水阀、排水阀均以日志方式模拟，并驱动对应的传感器状态；
//! 机盖、器件故障等外部输入通过终端命令模拟
class SpineImpl : public SubModule,
                  public Spine
{
 public:
  explicit SpineImpl(AppContext &app_ctx, Spine::Parent &parent);
  virtual ~SpineImpl();

 protected:
  virtual bool onInit(const tbox::Json &js) override;
  virtual bool onStart() override;
  virtual void onStop() override;
  virtual void toJson(tbox::Json &js) const override;

  virtual int waterLevel() const override { return water_level_; }
  virtual bool isDrumRotating() const override {
    return motor_speed_ != MotorSpeed::kStop && !sim_motor_error_;
  }
  virtual bool isInletValveOpen() const override { return inlet_valve_open_; }
  virtual bool isDrainValveOpen() const override { return drain_valve_open_; }
  virtual MotorSpeed motorSpeed() const override { return motor_speed_; }
  virtual MotorDirection motorDirection() const override { return motor_direction_; }

  virtual void setInletValve(Valve state) override;
  virtual void setDrainValve(Valve state) override;
  virtual void startMotor(MotorSpeed speed, MotorDirection direction) override;
  virtual void stopMotor() override;

  virtual void setPowerMode(PowerMode mode) override;
  virtual PowerMode powerMode() const override { return power_mode_; }

  virtual uint64_t simTimeMs() const override { return sim_time_ms_; }
  virtual uint32_t tickMs() const override { return tick_ms_; }
  virtual int timeScale() const override { return time_scale_; }
  virtual uint32_t estimateFillSecs(int levels) const override { return levels * fill_level_secs_; }
  virtual uint32_t estimateDrainSecs(int levels) const override {
    //! 排水速度按“满水位(5档)排空需 drain_full_secs_ 秒”折算
    return (levels * drain_full_secs_ + 4) / 5;
  }

 protected:
  void initShell();
  void onTick();
  void updateWater(uint64_t delta_sim_ms);
  void logWaterLevelSensor() const;

  //! 水位 / 滚筒旋转状态发生变化时通过 Parent 上报给 App，由 App 转给 brain 的动作
  void publishWaterLevelChanged();
  void publishDrumRotationIfChanged(bool old_rotating);

  //! 外设页面：注册页面与 WebSocket，向前端推送执行机构与传感器状态
  void startWeb();
  void stopWeb();
  void onWsConnected(const tbox::websocket::server::WsServer::ConnToken &token);
  void onWsDisconnected(const tbox::websocket::server::WsServer::ConnToken &token);
  void onWsTextMessage(const tbox::websocket::server::WsServer::ConnToken &token,
                       std::string &&text);
  void onSpineCommand(const tbox::websocket::server::WsServer::ConnToken &token,
                      const tbox::Json &js);
  std::string buildStateJson() const;
  void sendStateTo(const tbox::websocket::server::WsServer::ConnToken &token);
  void broadcastState();

  //! 终端模拟接口
  void setSimMotorError(bool is_error);
  void setSimInletError(bool is_error);
  void setSimDrainError(bool is_error);
  void setSimWaterLevel(int level);

 private:
  Spine::Parent &parent_;

  tbox::event::TimerEvent *tick_timer_ = nullptr;

  tbox::websocket::server::WsServer *ws_server_ = nullptr;
  std::set<tbox::websocket::server::WsServer::ConnToken> ws_clients_;

  int time_scale_ = 60;         //!< 仿真加速倍数：1 秒真实时间 = time_scale 秒仿真时间
  int tick_ms_ = 100;           //!< 仿真步进（真实毫秒）
  int fill_level_secs_ = 60;    //!< 每进一档水所需仿真秒数（约 1 分钟/档）
  int drain_full_secs_ = 60;    //!< 满水位(5档)排空所需仿真秒数（约 1 分钟排完）

  uint64_t sim_time_ms_ = 0;
  double water_progress_ = 0.0;  //!< 当前档位之间的进水进度 [0,1)

  int water_level_ = 0;
  bool inlet_valve_open_ = false;
  bool drain_valve_open_ = false;
  MotorSpeed motor_speed_ = MotorSpeed::kStop;
  MotorDirection motor_direction_ = MotorDirection::kForward;

  bool sim_motor_error_ = false;
  bool sim_inlet_error_ = false;
  bool sim_drain_error_ = false;

  PowerMode power_mode_ = PowerMode::kSleep;
};

}
}

#endif //WASHING_MACHINE_SPINE_IMPL_H