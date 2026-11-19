/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "spine_impl.h"

#include <string>

#include <tbox/base/log.h>
#include <tbox/base/defines.h>
#include <tbox/base/json.hpp>

namespace hevake {
namespace washing_machine {

SpineImpl::SpineImpl(AppContext &app_ctx, Spine::Parent &parent)
  : SubModule("spine", app_ctx)
  , parent_(parent)
{
  tick_timer_ = ctx().loop()->newTimerEvent("spine_tick");
}

SpineImpl::~SpineImpl()
{
  stopWeb();
  CHECK_DELETE_RESET_OBJ(tick_timer_);
}

bool SpineImpl::onInit(const tbox::Json &js)
{
  (void)js;

  const auto &cfg = app_ctx_.config();
  time_scale_ = cfg.sim_time_scale;
  tick_ms_ = cfg.sim_tick_ms;
  fill_level_secs_ = cfg.fill_level_secs;
  drain_full_secs_ = cfg.drain_full_secs;

  initShell();
  return true;
}

bool SpineImpl::onStart()
{
  tick_timer_->initialize(std::chrono::milliseconds(tick_ms_), tbox::event::Event::Mode::kPersist);
  tick_timer_->setCallback([this] { onTick(); });
  if (power_mode_ == PowerMode::kWork)
    tick_timer_->enable();

  logWaterLevelSensor();
  startWeb();
  return true;
}

void SpineImpl::onStop()
{
  stopWeb();
  tick_timer_->disable();
  stopMotor();
  setInletValve(Valve::kClose);
  setDrainValve(Valve::kClose);
}

void SpineImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["sim_time_ms"] = sim_time_ms_;
  js["water_level"] = water_level_;
  js["drum_rotating"] = isDrumRotating();
  js["inlet_valve_open"] = inlet_valve_open_;
  js["drain_valve_open"] = drain_valve_open_;
  js["motor_speed"] = static_cast<int>(motor_speed_);
  js["motor_direction"] = static_cast<int>(motor_direction_);
  js["sim_motor_error"] = sim_motor_error_;
  js["sim_inlet_error"] = sim_inlet_error_;
  js["sim_drain_error"] = sim_drain_error_;
  js["power_mode"] = ToString(power_mode_);
  js["time_scale"] = time_scale_;
  js["tick_ms"] = tick_ms_;
  js["fill_level_secs"] = fill_level_secs_;
  js["drain_full_secs"] = drain_full_secs_;
  js["water_progress"] = water_progress_;
  js["web_clients"] = static_cast<int>(ws_clients_.size());
}

void SpineImpl::setPowerMode(PowerMode mode)
{
  if (power_mode_ == mode)
    return;

  power_mode_ = mode;
  if (mode == PowerMode::kSleep) {
    tick_timer_->disable();
    stopMotor();
    setInletValve(Valve::kClose);
    setDrainValve(Valve::kClose);
    LogInfo("[SPINE] Power mode: Sleep");
    app_ctx_.recorder().important("进入休眠模式");
  } else {
    tick_timer_->enable();
    LogInfo("[SPINE] Power mode: Work");
    app_ctx_.recorder().important("进入工作模式");
  }

  broadcastState();
}

void SpineImpl::onTick()
{
  const uint64_t delta_sim_ms = static_cast<uint64_t>(tick_ms_) * time_scale_;
  sim_time_ms_ += delta_sim_ms;
  updateWater(delta_sim_ms);
}

void SpineImpl::updateWater(uint64_t delta_sim_ms)
{
  double delta_level = 0.0;
  if (inlet_valve_open_ && !sim_inlet_error_)
    delta_level += static_cast<double>(delta_sim_ms) / (fill_level_secs_ * 1000.0);
  if (drain_valve_open_ && !sim_drain_error_) {
    //! 满水位(5档)用 drain_full_secs_ 秒排空
    const double levels_per_ms = 5.0 / (drain_full_secs_ * 1000.0);
    delta_level -= static_cast<double>(delta_sim_ms) * levels_per_ms;
  }

  if (delta_level == 0.0)
    return;

  water_progress_ += delta_level;

  while (water_progress_ >= 1.0 && water_level_ < 5) {
    water_progress_ -= 1.0;
    ++water_level_;
    logWaterLevelSensor();
    publishWaterLevelChanged();
    broadcastState();
  }
  while (water_progress_ <= -1.0 && water_level_ > 0) {
    water_progress_ += 1.0;
    --water_level_;
    logWaterLevelSensor();
    publishWaterLevelChanged();
    broadcastState();
  }

  if (water_level_ >= 5 && water_progress_ > 0.0)
    water_progress_ = 0.0;
  if (water_level_ <= 0 && water_progress_ < 0.0)
    water_progress_ = 0.0;
}

void SpineImpl::logWaterLevelSensor() const
{
  std::string bar;
  for (int i = 1; i <= 5; ++i)
    bar += (i <= water_level_ ? "█" : "░");
  LogInfo("[SPINE][SENSOR] Water level: %d [%s]", water_level_, bar.c_str());
  app_ctx_.recorder().debug("水位检测：" + std::to_string(water_level_) + " 档");
}

void SpineImpl::publishWaterLevelChanged()
{
  parent_.on_Spine_waterLevelChanged(water_level_);
}

void SpineImpl::publishDrumRotationIfChanged(bool old_rotating)
{
  const bool is_rotating = isDrumRotating();
  if (is_rotating != old_rotating)
    parent_.on_Spine_drumRotationChanged(is_rotating);
}

void SpineImpl::setInletValve(Valve state)
{
  if (state == Valve::kOpen) {
    if (power_mode_ == PowerMode::kSleep) {
      LogWarn("[SPINE] Inlet valve ignored in sleep mode");
      return;
    }
    if (inlet_valve_open_)
      return;
    inlet_valve_open_ = true;
    LogInfo("[SPINE][VALVE] Inlet valve: open");
    app_ctx_.recorder().info("进水阀打开");
  } else {
    if (!inlet_valve_open_)
      return;
    inlet_valve_open_ = false;
    LogInfo("[SPINE][VALVE] Inlet valve: closed");
    app_ctx_.recorder().info("进水阀关闭");
  }

  broadcastState();
}

void SpineImpl::setDrainValve(Valve state)
{
  if (state == Valve::kOpen) {
    if (power_mode_ == PowerMode::kSleep) {
      LogWarn("[SPINE] Drain valve ignored in sleep mode");
      return;
    }
    if (drain_valve_open_)
      return;
    drain_valve_open_ = true;
    LogInfo("[SPINE][VALVE] Drain valve: open");
    app_ctx_.recorder().info("排水阀打开");
  } else {
    if (!drain_valve_open_)
      return;
    drain_valve_open_ = false;
    LogInfo("[SPINE][VALVE] Drain valve: closed");
    app_ctx_.recorder().info("排水阀关闭");
  }

  broadcastState();
}

void SpineImpl::startMotor(MotorSpeed speed, MotorDirection direction)
{
  if (speed == MotorSpeed::kStop) {
    stopMotor();
    return;
  }

  if (power_mode_ == PowerMode::kSleep) {
    LogWarn("[SPINE] Motor start ignored in sleep mode");
    return;
  }

  if (motor_speed_ == speed && motor_direction_ == direction)
    return;

  const bool old_rotating = isDrumRotating();
  motor_speed_ = speed;
  motor_direction_ = direction;

  LogInfo("[SPINE][MOTOR] Motor: %s%s",
          speed == MotorSpeed::kSlow ? "slow " : "fast ",
          direction == MotorDirection::kForward ? "forward" : "reverse");
  app_ctx_.recorder().info(std::string("电机") +
      (speed == MotorSpeed::kSlow ? "慢速" : "快速") +
      (direction == MotorDirection::kForward ? "正转" : "反转"));
  LogInfo("[SPINE][SENSOR] Drum rotation sensor: %s",
          isDrumRotating() ? "rotating" : "not rotating");

  publishDrumRotationIfChanged(old_rotating);
  broadcastState();
}

void SpineImpl::stopMotor()
{
  if (motor_speed_ == MotorSpeed::kStop)
    return;

  const bool old_rotating = isDrumRotating();
  motor_speed_ = MotorSpeed::kStop;
  LogInfo("[SPINE][MOTOR] Motor: stopped");
  app_ctx_.recorder().info("电机停止");
  LogInfo("[SPINE][SENSOR] Drum rotation sensor: stopped");

  publishDrumRotationIfChanged(old_rotating);
  broadcastState();
}

void SpineImpl::setSimMotorError(bool is_error)
{
  if (sim_motor_error_ == is_error)
    return;

  const bool old_rotating = isDrumRotating();
  sim_motor_error_ = is_error;
  LogInfo("[SPINE][SIM] Simulate motor error: %s", is_error ? "on (motor will not rotate)" : "off");
  app_ctx_.recorder().warn(std::string("模拟电机故障：") + (is_error ? "开" : "关"));
  LogInfo("[SPINE][SENSOR] Drum rotation sensor: %s",
          isDrumRotating() ? "rotating" : "not rotating");

  publishDrumRotationIfChanged(old_rotating);
  broadcastState();
}

void SpineImpl::setSimInletError(bool is_error)
{
  if (sim_inlet_error_ == is_error)
    return;

  sim_inlet_error_ = is_error;
  LogInfo("[SPINE][SIM] Simulate inlet blockage: %s", is_error ? "on (water level will not rise)" : "off");
  app_ctx_.recorder().warn(std::string("模拟进水堵塞：") + (is_error ? "开" : "关"));
  broadcastState();
}

void SpineImpl::setSimDrainError(bool is_error)
{
  if (sim_drain_error_ == is_error)
    return;

  sim_drain_error_ = is_error;
  LogInfo("[SPINE][SIM] Simulate drain blockage: %s", is_error ? "on (water level will not drop)" : "off");
  app_ctx_.recorder().warn(std::string("模拟排水堵塞：") + (is_error ? "开" : "关"));
  broadcastState();
}

void SpineImpl::setSimWaterLevel(int level)
{
  if (power_mode_ == PowerMode::kSleep) {
    LogWarn("[SPINE] Water level sensor is unavailable in sleep mode");
    //! 休眠中拒绝修改，但仍推送一次当前状态，便于页面回弹
    broadcastState();
    return;
  }

  if (level < 0)
    level = 0;
  if (level > 5)
    level = 5;

  water_progress_ = 0.0;
  water_level_ = level;
  LogInfo("[SPINE][SIM] Set water level directly: %d", level);
  logWaterLevelSensor();
  publishWaterLevelChanged();
  broadcastState();
}

}
}