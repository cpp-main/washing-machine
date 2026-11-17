/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "config_impl.h"

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/terminal/helper.h>
#include <tbox/util/json.h>
#include <tbox/util/string.h>

namespace hevake {
namespace washing_machine {

ConfigImpl::ConfigImpl(tbox::main::Context &ctx)
  : tbox::main::Module("config", ctx)
{ }

void ConfigImpl::onFillDefaultConfig(tbox::Json &js) const
{
  const Config def;
  js["sim_time_scale"] = def.sim_time_scale;
  js["sim_tick_ms"] = def.sim_tick_ms;
  js["fill_level_secs"] = def.fill_level_secs;
  js["drain_full_secs"] = def.drain_full_secs;
  js["wash_reverse_secs"] = def.wash_reverse_secs;
  js["inlet_timeout_secs"] = def.inlet_timeout_secs;
  js["drain_timeout_secs"] = def.drain_timeout_secs;
  js["motor_check_secs"] = def.motor_check_secs;
  js["soak_stir_interval_secs"] = def.soak_stir_interval_secs;
  js["soak_stir_duration_secs"] = def.soak_stir_duration_secs;
  js["idle_sleep_secs"] = def.idle_sleep_secs;
  js["http_bind"] = def.http_bind;
  js["audio_done_file"] = def.audio_done_file;
  js["audio_fault_file"] = def.audio_fault_file;
}

bool ConfigImpl::onInit(const tbox::Json &js)
{
  tbox::util::json::GetField(js, "sim_time_scale", config_.sim_time_scale);
  tbox::util::json::GetField(js, "sim_tick_ms", config_.sim_tick_ms);
  tbox::util::json::GetField(js, "fill_level_secs", config_.fill_level_secs);
  tbox::util::json::GetField(js, "drain_full_secs", config_.drain_full_secs);
  tbox::util::json::GetField(js, "wash_reverse_secs", config_.wash_reverse_secs);
  tbox::util::json::GetField(js, "inlet_timeout_secs", config_.inlet_timeout_secs);
  tbox::util::json::GetField(js, "drain_timeout_secs", config_.drain_timeout_secs);
  tbox::util::json::GetField(js, "motor_check_secs", config_.motor_check_secs);
  tbox::util::json::GetField(js, "soak_stir_interval_secs", config_.soak_stir_interval_secs);
  tbox::util::json::GetField(js, "soak_stir_duration_secs", config_.soak_stir_duration_secs);
  tbox::util::json::GetField(js, "idle_sleep_secs", config_.idle_sleep_secs);
  //! 兼容旧配置键 hmi_http_bind：默认配置会先合并 http_bind，
  //! 因此当 http_bind 仍为默认值且存在旧键时，优先采用旧键
  std::string legacy_http_bind;
  const bool has_legacy_http_bind =
      tbox::util::json::GetField(js, "hmi_http_bind", legacy_http_bind);
  tbox::util::json::GetField(js, "http_bind", config_.http_bind);
  if (has_legacy_http_bind && config_.http_bind == Config().http_bind)
    config_.http_bind = legacy_http_bind;
  tbox::util::json::GetField(js, "audio_done_file", config_.audio_done_file);
  tbox::util::json::GetField(js, "audio_fault_file", config_.audio_fault_file);

  if (config_.sim_time_scale < 1)
    config_.sim_time_scale = 1;
  if (config_.sim_tick_ms < 20)
    config_.sim_tick_ms = 20;
  if (config_.sim_tick_ms > 5000)
    config_.sim_tick_ms = 5000;
  if (config_.fill_level_secs < 1)
    config_.fill_level_secs = 1;
  if (config_.drain_full_secs < 1)
    config_.drain_full_secs = 1;
  if (config_.wash_reverse_secs < 1)
    config_.wash_reverse_secs = 1;
  if (config_.inlet_timeout_secs < 1)
    config_.inlet_timeout_secs = 1;
  if (config_.drain_timeout_secs < 1)
    config_.drain_timeout_secs = 1;
  if (config_.motor_check_secs < 1)
    config_.motor_check_secs = 1;
  if (config_.soak_stir_interval_secs < 1)
    config_.soak_stir_interval_secs = 1;
  if (config_.soak_stir_duration_secs < 1)
    config_.soak_stir_duration_secs = 1;
  if (config_.idle_sleep_secs < 1)
    config_.idle_sleep_secs = 1;

  initShell();
  return true;
}

void ConfigImpl::toJson(tbox::Json &js) const
{
  js["sim_time_scale"] = config_.sim_time_scale;
  js["sim_tick_ms"] = config_.sim_tick_ms;
  js["fill_level_secs"] = config_.fill_level_secs;
  js["drain_full_secs"] = config_.drain_full_secs;
  js["wash_reverse_secs"] = config_.wash_reverse_secs;
  js["inlet_timeout_secs"] = config_.inlet_timeout_secs;
  js["drain_timeout_secs"] = config_.drain_timeout_secs;
  js["motor_check_secs"] = config_.motor_check_secs;
  js["soak_stir_interval_secs"] = config_.soak_stir_interval_secs;
  js["soak_stir_duration_secs"] = config_.soak_stir_duration_secs;
  js["idle_sleep_secs"] = config_.idle_sleep_secs;
  js["http_bind"] = config_.http_bind;
  js["audio_done_file"] = config_.audio_done_file;
  js["audio_fault_file"] = config_.audio_fault_file;
}

void ConfigImpl::initShell()
{
  using namespace tbox::terminal;
  auto &shell = *ctx().terminal();

  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  {
    auto func_node = shell.createFuncNode(
      [this](const Session &s, const Args) {
        tbox::Json js;
        toJson(js);
        auto js_str = js.dump(2);
        tbox::util::string::Replace(js_str, "\n", "\r\n");
        s.send(js_str);
        s.send("\r\n");
      },
      "dump as json"
    );
    shell.mountNode(dir_node, func_node, "dump");
  }

#define ADD_FUNC(value_name) \
  tbox::terminal::AddFuncNode(shell, dir_node, #value_name, config_.value_name)

  ADD_FUNC(sim_time_scale);
  ADD_FUNC(sim_tick_ms);
  ADD_FUNC(fill_level_secs);
  ADD_FUNC(drain_full_secs);
  ADD_FUNC(wash_reverse_secs);
  ADD_FUNC(inlet_timeout_secs);
  ADD_FUNC(drain_timeout_secs);
  ADD_FUNC(motor_check_secs);
  ADD_FUNC(soak_stir_interval_secs);
  ADD_FUNC(soak_stir_duration_secs);
  ADD_FUNC(idle_sleep_secs);
  ADD_FUNC(http_bind);
  ADD_FUNC(audio_done_file);
  ADD_FUNC(audio_fault_file);

#undef ADD_FUNC
}

}
}