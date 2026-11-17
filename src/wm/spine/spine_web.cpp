/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "spine_impl.h"

#include <algorithm>
#include <functional>

#include <tbox/base/defines.h>
#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/http/server/server.h>
#include <tbox/util/json.h>

#include "spine_page.h"

namespace hevake {
namespace washing_machine {

namespace {
const char* MotorSpeedToString(MotorSpeed speed)
{
  switch (speed) {
    case MotorSpeed::kStop: return "Stop";
    case MotorSpeed::kSlow: return "Slow";
    case MotorSpeed::kFast: return "Fast";
  }
  return "Unknown";
}

const char* MotorDirectionToString(MotorDirection direction)
{
  switch (direction) {
    case MotorDirection::kForward: return "Forward";
    case MotorDirection::kReverse: return "Reverse";
  }
  return "Unknown";
}

void SendWsError(tbox::websocket::server::WsServer *server,
                 const tbox::websocket::server::WsServer::ConnToken &token,
                 const std::string &text)
{
  if (server == nullptr)
    return;

  tbox::Json js;
  js["type"] = "error";
  js["text"] = text;
  server->send(token, js.dump());
}
}

void SpineImpl::startWeb()
{
  auto &http = app_ctx_.http();
  if (!http.isRunning()) {
    LogWarn("[SPINE] Web UI disabled: HTTP service unavailable");
    return;
  }

  auto *http_server = http.server();
  http_server->use(
    [](tbox::http::server::ContextSptr ctx, const tbox::http::server::NextFunc &next) {
      if (ctx->req().url.path == "/spine") {
        ctx->res().status_code = tbox::http::StatusCode::k200_OK;
        ctx->res().headers["Content-Type"] = "text/html; charset=utf-8";
        ctx->res().body = kSpineWebPage;
        return;
      }
      next();
    });

  ws_server_ = new tbox::websocket::server::WsServer(ctx().loop());
  if (!ws_server_->initialize(http_server, "/spine/ws")) {
    LogErr("[SPINE] WebSocket server init failed");
    CHECK_DELETE_RESET_OBJ(ws_server_);
    return;
  }

  using namespace std::placeholders;
  ws_server_->setConnectedCallback(std::bind(&SpineImpl::onWsConnected, this, _1));
  ws_server_->setDisconnectedCallback(std::bind(&SpineImpl::onWsDisconnected, this, _1));
  ws_server_->setTextMessageCallback(std::bind(&SpineImpl::onWsTextMessage, this, _1, _2));

  if (!ws_server_->start()) {
    LogErr("[SPINE] WebSocket server start failed");
    ws_server_->cleanup();
    CHECK_DELETE_RESET_OBJ(ws_server_);
    return;
  }

  LogDbg("[SPINE][WEB] Peripherals page URL: http://%s/spine",
         app_ctx_.config().http_bind.c_str());
}

void SpineImpl::stopWeb()
{
  if (ws_server_ != nullptr) {
    ws_server_->stop();
    ws_server_->cleanup();
    CHECK_DELETE_RESET_OBJ(ws_server_);
  }

  ws_clients_.clear();
}

void SpineImpl::onWsConnected(const tbox::websocket::server::WsServer::ConnToken &token)
{
  if (!ws_clients_.insert(token).second)
    return;

  LogDbg("[SPINE][WEB] WebSocket client connected, total %d", static_cast<int>(ws_clients_.size()));
  sendStateTo(token);
}

void SpineImpl::onWsDisconnected(const tbox::websocket::server::WsServer::ConnToken &token)
{
  ws_clients_.erase(token);
  LogDbg("[SPINE][WEB] WebSocket client disconnected, total %d", static_cast<int>(ws_clients_.size()));
}

void SpineImpl::onWsTextMessage(const tbox::websocket::server::WsServer::ConnToken &token,
                                std::string &&text)
{
  tbox::Json js;
  if (!tbox::util::json::Parse(text, js)) {
    LogWarn("[SPINE][WEB] Unable to parse WebSocket message: %s", text.c_str());
    SendWsError(ws_server_, token, "invalid json");
    return;
  }

  onSpineCommand(token, js);
}

void SpineImpl::onSpineCommand(const tbox::websocket::server::WsServer::ConnToken &token,
                               const tbox::Json &js)
{
  std::string cmd;
  if (!tbox::util::json::GetField(js, "cmd", cmd)) {
    SendWsError(ws_server_, token, "missing cmd");
    return;
  }

  LogDbg("[SPINE][WEB] WebSocket command: %s", cmd.c_str());

  if (cmd == "get_state") {
    sendStateTo(token);
    return;
  }

  if (cmd == "set_water_level") {
    int value = 0;
    if (!tbox::util::json::HasNumberField(js, "value") ||
        !tbox::util::json::GetField(js, "value", value)) {
      SendWsError(ws_server_, token, "invalid water level");
    } else {
      setSimWaterLevel(std::max(0, std::min(5, value)));
    }

  } else if (cmd == "set_motor_error" ||
             cmd == "set_inlet_error" ||
             cmd == "set_drain_error") {
    bool value = false;
    if (!tbox::util::json::HasBooleanField(js, "value") ||
        !tbox::util::json::GetField(js, "value", value)) {
      SendWsError(ws_server_, token, "invalid boolean value");
    } else if (cmd == "set_motor_error") {
      setSimMotorError(value);
    } else if (cmd == "set_inlet_error") {
      setSimInletError(value);
    } else {
      setSimDrainError(value);
    }

  } else {
    SendWsError(ws_server_, token, "unknown command");
  }
}

std::string SpineImpl::buildStateJson() const
{
  tbox::Json js;
  js["type"] = "sim_state";
  js["water_level"] = water_level_;
  js["water_progress"] = water_progress_;
  js["inlet_valve_open"] = inlet_valve_open_;
  js["drain_valve_open"] = drain_valve_open_;
  js["motor_speed"] = MotorSpeedToString(motor_speed_);
  js["motor_direction"] = MotorDirectionToString(motor_direction_);
  js["drum_rotating"] = isDrumRotating();
  js["power_mode"] = ToString(power_mode_);
  js["sim_motor_error"] = sim_motor_error_;
  js["sim_inlet_error"] = sim_inlet_error_;
  js["sim_drain_error"] = sim_drain_error_;
  js["sim_time_ms"] = sim_time_ms_;
  return js.dump();
}

void SpineImpl::sendStateTo(const tbox::websocket::server::WsServer::ConnToken &token)
{
  if (ws_server_ == nullptr)
    return;
  ws_server_->send(token, buildStateJson());
}

void SpineImpl::broadcastState()
{
  if (ws_server_ == nullptr || ws_clients_.empty())
    return;

  const std::string text = buildStateJson();
  const auto clients = ws_clients_;
  for (const auto &token : clients)
    ws_server_->send(token, text);
}

}
}