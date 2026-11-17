/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "hmi_impl.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/base/defines.h>
#include <tbox/http/server/server.h>
#include <tbox/util/json.h>

#include "common/display_name.h"
#include "web_page.h"

namespace hevake {
namespace washing_machine {

namespace {
bool ReadFileContent(const std::string &path, std::string &content)
{
  std::ifstream ifs(path, std::ios::binary);
  if (!ifs)
    return false;

  content.assign(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
  return true;
}

}

HmiImpl::HmiImpl(AppContext &app_ctx, Hmi::Parent &parent)
  : SubModule("hmi", app_ctx)
  , parent_(parent)
{ }

HmiImpl::~HmiImpl()
{
  stopWeb();
}

bool HmiImpl::onInit(const tbox::Json &js)
{
  (void)js;

  const auto &cfg = app_ctx_.config();
  audio_done_file_ = cfg.audio_done_file;
  audio_fault_file_ = cfg.audio_fault_file;

  std::string ignored;
  if (!ReadFileContent(audio_done_file_, ignored))
    LogWarn("[HMI] Done audio file not found: %s", audio_done_file_.c_str());
  if (!ReadFileContent(audio_fault_file_, ignored))
    LogWarn("[HMI] Fault audio file not found: %s", audio_fault_file_.c_str());

  initShell();
  return true;
}

bool HmiImpl::onStart()
{
  renderWaterLevelLeds();
  renderModeLeds();
  renderDisplay();

  startWeb();
  return true;
}

void HmiImpl::onStop()
{
  stopWeb();
}

void HmiImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["water_level"] = water_level_;
  js["wash_mode"] = ToString(mode_);
  js["lid_open"] = is_lid_open_;
  js["work_state"] = ToString(work_state_);
  js["remaining_secs"] = remaining_secs_;
  js["fault_code"] = static_cast<int>(fault_code_);
  js["power_mode"] = ToString(power_mode_);
  js["current_action"] = current_action_;
  js["web_enabled"] = (ws_server_ != nullptr);
  js["web_clients"] = static_cast<int>(ws_clients_.size());
  js["audio_done_file"] = audio_done_file_;
  js["audio_fault_file"] = audio_fault_file_;
  js["last_display_line"] = last_display_line_;
}

void HmiImpl::onWorkStateChanged(WorkState state)
{
  if (work_state_ == state)
    return;

  work_state_ = state;
  if (state == WorkState::kIdle)
    current_action_.clear();
  LogDbg("[HMI] Machine state: %s", ToString(state));
  app_ctx_.recorder().info(std::string("机器状态：") + DisplayName(state));
  renderDisplay();
  broadcastState();
}

void HmiImpl::onCurrentActionChanged(const std::string &action)
{
  if (current_action_ == action)
    return;

  current_action_ = action;
  if (!action.empty()) {
    LogDbg("[HMI][DISPLAY] Current action: %s", action.c_str());
    app_ctx_.recorder().debug(std::string("当前动作：") + DisplayName(action));
  }
  renderDisplay();
  broadcastState();
}

void HmiImpl::onRemainingTimeChanged(uint32_t remaining_secs)
{
  remaining_secs_ = remaining_secs;
  renderDisplay();
  broadcastState();
}

void HmiImpl::onFaultChanged(FaultCode code)
{
  if (fault_code_ == code)
    return;

  fault_code_ = code;
  if (code != FaultCode::kNone)
    playBuzzer("fault");

  renderDisplay();
  broadcastState();
}

void HmiImpl::onWorkFinished()
{
  playBuzzer("done");
}

void HmiImpl::onPowerModeChanged(PowerMode mode)
{
  if (power_mode_ == mode)
    return;

  power_mode_ = mode;
  LogDbg("[HMI] Power mode: %s", ToString(mode));
  app_ctx_.recorder().info(std::string("电源模式：") + DisplayName(mode));

  if (mode == PowerMode::kSleep)
    current_action_.clear();

  renderWaterLevelLeds();
  renderModeLeds();
  renderDisplay();
  broadcastState();
}

void HmiImpl::renderWaterLevelLeds()
{
  if (power_mode_ == PowerMode::kSleep) {
    LogDbg("[HMI][LED] Water level LEDs: off (sleep)");
    return;
  }

  std::string leds;
  for (int i = 1; i <= 5; ++i) {
    if (i > 1)
      leds += ' ';
    leds += (i == water_level_ ? "●" : "○");
  }
  LogDbg("[HMI][LED] Water level LEDs: %s (%d/5)", leds.c_str(), water_level_);
}

void HmiImpl::renderModeLeds()
{
  if (power_mode_ == PowerMode::kSleep) {
    LogDbg("[HMI][LED] Mode LEDs: off (sleep)");
    return;
  }

  auto mark = [this](WashMode mode) { return mode_ == mode ? "●" : "○"; };
  LogDbg("[HMI][LED] Mode LEDs: Normal[%s] Quick[%s] Spin[%s]",
          mark(WashMode::kNormal), mark(WashMode::kQuick), mark(WashMode::kSpin));
}

void HmiImpl::renderDisplay()
{
  char digits[8] = "--";
  std::string line;

  if (power_mode_ == PowerMode::kSleep) {
    line = "Sleep";

  } else if (fault_code_ != FaultCode::kNone) {
    snprintf(digits, sizeof(digits), "%02d", static_cast<int>(fault_code_));
    line = std::string("Fault ") + digits + ": " + ToString(fault_code_);

  } else if (work_state_ == WorkState::kRunning ||
             work_state_ == WorkState::kPaused) {
    auto minutes = (remaining_secs_ + 59) / 60;
    snprintf(digits, sizeof(digits), "%02u", static_cast<unsigned>(minutes));
    line = "Remaining " + std::to_string(minutes) + " min";
    if (!current_action_.empty())
      line += " | Action: " + current_action_;
    if (work_state_ == WorkState::kPaused)
      line += " (Paused)";

  } else {
    line = "Idle";
  }

  if (line == last_display_line_)
    return;

  last_display_line_ = line;
  LogDbg("[HMI][DISPLAY] [%s] %s", digits, line.c_str());
}

bool HmiImpl::checkPanelAvailable(const char *action)
{
  if (power_mode_ == PowerMode::kWork) {
    //! 面板操作可作为用户活动，Brain 在空闲时会据此重置休眠计时
    parent_.on_Hmi_userActivity();
    return true;
  }

  LogWarn("[HMI] %s ignored: panel is off (sleep mode)", action);
  app_ctx_.recorder().warn("休眠模式下忽略面板操作");
  broadcastNotice("休眠中，面板不可用，请先按电源键唤醒");
  return false;
}

void HmiImpl::pressWaterLevelButton()
{
  LogDbg("[HMI][BUTTON] Water level button");
  app_ctx_.recorder().info("按下水位选择按钮");
  if (!checkPanelAvailable("water level button"))
    return;
  if (work_state_ != WorkState::kIdle) {
    LogWarn("[HMI] Cannot change water level while running, keep level %d", water_level_);
    app_ctx_.recorder().warn("非空闲状态，忽略水位调节");
    broadcastState();
    return;
  }

  water_level_ = water_level_ % 5 + 1;
  app_ctx_.recorder().info("选择水位：" + std::to_string(water_level_) + " 档");
  renderWaterLevelLeds();
  broadcastState();
}

void HmiImpl::pressModeButton()
{
  LogDbg("[HMI][BUTTON] Mode button");
  app_ctx_.recorder().info("按下模式选择按钮");
  if (!checkPanelAvailable("mode button"))
    return;
  if (work_state_ != WorkState::kIdle) {
    LogWarn("[HMI] Cannot change mode while running, keep %s", ToString(mode_));
    app_ctx_.recorder().warn("非空闲状态，忽略模式切换");
    broadcastState();
    return;
  }

  switch (mode_) {
    case WashMode::kNormal: mode_ = WashMode::kQuick;  break;
    case WashMode::kQuick:  mode_ = WashMode::kSpin;   break;
    case WashMode::kSpin:   mode_ = WashMode::kNormal; break;
  }
  app_ctx_.recorder().info(std::string("选择模式：") + DisplayName(mode_));
  renderModeLeds();
  broadcastState();
}

void HmiImpl::pressStartPauseButton()
{
  LogImportant("[HMI][BUTTON] Start/pause button");
  app_ctx_.recorder().info("按下开始/暂停按钮");
  if (!checkPanelAvailable("start/pause button"))
    return;
  parent_.on_Hmi_startPausePressed();
}

void HmiImpl::pressStopButton()
{
  LogImportant("[HMI][BUTTON] Stop button");
  app_ctx_.recorder().info("按下停止按钮");
  if (!checkPanelAvailable("stop button"))
    return;
  parent_.on_Hmi_stopPressed();
}

void HmiImpl::pressPowerButton()
{
  LogImportant("[HMI][BUTTON] Power button");
  app_ctx_.recorder().info("按下电源键");
  parent_.on_Hmi_powerPressed();
}

void HmiImpl::setLidOpen(bool is_open)
{
  if (!checkPanelAvailable("lid sensor"))
    return;

  if (is_lid_open_ == is_open)
    return;

  is_lid_open_ = is_open;
  LogInfo("[HMI][SENSOR] Lid sensor: %s", is_open ? "open" : "closed");
  app_ctx_.recorder().info(std::string("机盖") + (is_open ? "打开" : "关上"));

  parent_.on_Hmi_lidStatusChanged(is_open);
  broadcastState();
}

void HmiImpl::savePersonalization()
{
  if (!checkPanelAvailable("save personalization"))
    return;

  auto &settings = app_ctx_.database().settings();

  db::Settings::WashPreference preference;
  preference.water_level = water_level_;
  preference.mode = mode_;

  if (settings.saveWashPreference(preference)) {
    const std::string text = std::string("个性化设置已保存：水位 ") +
        std::to_string(water_level_) + " 档，模式 " + DisplayName(mode_);
    LogImportant("[HMI] %s", text.c_str());
    app_ctx_.recorder().important(text);
    broadcastNotice(text);
  } else {
    const std::string text = "保存个性化设置失败";
    LogErr("[HMI] %s", text.c_str());
    app_ctx_.recorder().error(text);
    broadcastNotice(text);
  }

  broadcastState();
}

void HmiImpl::usePersonalization()
{
  if (!checkPanelAvailable("use personalization"))
    return;

  if (work_state_ != WorkState::kIdle) {
    const std::string text = "请在空闲状态下使用个性化设置";
    LogWarn("[HMI] %s", text.c_str());
    app_ctx_.recorder().warn(text);
    broadcastNotice(text);
    return;
  }

  const auto &settings = app_ctx_.database().settings();
  db::Settings::WashPreference preference;
  if (!settings.getWashPreference(preference)) {
    const std::string text = "尚未保存个性化设置";
    LogWarn("[HMI] %s", text.c_str());
    app_ctx_.recorder().warn(text);
    broadcastNotice(text);
    return;
  }

  water_level_ = preference.water_level;
  mode_ = preference.mode;

  const std::string text = std::string("已应用个性化设置：水位 ") +
      std::to_string(water_level_) + " 档，模式 " + DisplayName(mode_);
  LogImportant("[HMI] %s", text.c_str());
  app_ctx_.recorder().important(text);

  renderWaterLevelLeds();
  renderModeLeds();
  broadcastState();
  broadcastNotice(text);
}

void HmiImpl::playBuzzer(const char *kind)
{
  const bool is_done = (strcmp(kind, "done") == 0);
  const std::string &file = is_done ? audio_done_file_ : audio_fault_file_;

  LogInfo("[HMI][BUZZER] Playing audio file: %s", file.c_str());
  if (is_done)
    app_ctx_.recorder().important("蜂鸣器完成提示音：" + file);
  else
    app_ctx_.recorder().warn("蜂鸣器故障提示音：" + file);

  broadcastBuzzer(kind, is_done ? "/audio/done.wav" : "/audio/fault.wav");
}

std::string HmiImpl::buildStateJson() const
{
  char digits[8] = "--";
  std::string display_text;

  if (power_mode_ == PowerMode::kSleep) {
    display_text = "休眠中（按电源键唤醒）";

  } else if (fault_code_ != FaultCode::kNone) {
    snprintf(digits, sizeof(digits), "%02d", static_cast<int>(fault_code_));
    display_text = std::string("故障码 ") + digits + "：" + DisplayName(fault_code_);

  } else if (work_state_ == WorkState::kRunning ||
             work_state_ == WorkState::kPaused) {
    const auto minutes = (remaining_secs_ + 59) / 60;
    snprintf(digits, sizeof(digits), "%02u", static_cast<unsigned>(minutes));
    display_text = "剩余 " + std::to_string(minutes) + " 分钟";
    if (work_state_ == WorkState::kPaused)
      display_text += "（暂停）";

  } else {
    display_text = "待机";
  }

  tbox::Json js;
  js["type"] = "state";
  js["work_state"] = ToString(work_state_);
  js["power_mode"] = ToString(power_mode_);
  js["water_level"] = water_level_;
  js["mode"] = ToString(mode_);
  js["fault_code"] = static_cast<int>(fault_code_);
  js["fault_text"] = ToString(fault_code_);
  js["remaining_secs"] = remaining_secs_;
  js["remaining_minutes"] = (remaining_secs_ + 59) / 60;
  js["display"] = digits;
  js["display_text"] = display_text;
  js["current_action"] = current_action_;
  js["lid_open"] = is_lid_open_;

  const auto &settings = app_ctx_.database().settings();
  const bool has_personalization = settings.hasWashPreference();
  js["has_personalization"] = has_personalization;
  if (has_personalization) {
    db::Settings::WashPreference preference;
    settings.getWashPreference(preference);
    js["saved_water_level"] = preference.water_level;
    js["saved_mode"] = ToString(preference.mode);
  } else {
    js["saved_water_level"] = 0;
    js["saved_mode"] = "";
  }

  return js.dump();
}

void HmiImpl::sendStateTo(const tbox::websocket::server::WsServer::ConnToken &token)
{
  if (ws_server_ == nullptr)
    return;
  ws_server_->send(token, buildStateJson());
}

void HmiImpl::broadcastState()
{
  if (ws_server_ == nullptr || ws_clients_.empty())
    return;

  const std::string text = buildStateJson();
  const auto clients = ws_clients_;
  for (const auto &token : clients)
    ws_server_->send(token, text);
}

void HmiImpl::broadcastBuzzer(const char *kind, const char *audio_url)
{
  if (ws_server_ == nullptr || ws_clients_.empty())
    return;

  tbox::Json js;
  js["type"] = "buzzer";
  js["kind"] = kind;
  js["audio"] = audio_url;
  const std::string text = js.dump();

  const auto clients = ws_clients_;
  for (const auto &token : clients)
    ws_server_->send(token, text);
}

void HmiImpl::broadcastNotice(const std::string &text)
{
  if (ws_server_ == nullptr || ws_clients_.empty())
    return;

  tbox::Json js;
  js["type"] = "notice";
  js["text"] = text;
  const std::string payload = js.dump();

  const auto clients = ws_clients_;
  for (const auto &token : clients)
    ws_server_->send(token, payload);
}

void HmiImpl::onWsConnected(const tbox::websocket::server::WsServer::ConnToken &token)
{
  if (!ws_clients_.insert(token).second)
    return;

  LogDbg("[HMI][WEB] WebSocket client connected, total %d", static_cast<int>(ws_clients_.size()));
  sendStateTo(token);
}

void HmiImpl::onWsDisconnected(const tbox::websocket::server::WsServer::ConnToken &token)
{
  ws_clients_.erase(token);
  LogDbg("[HMI][WEB] WebSocket client disconnected, total %d", static_cast<int>(ws_clients_.size()));
}

void HmiImpl::onWsTextMessage(const tbox::websocket::server::WsServer::ConnToken &token,
                              std::string &&text)
{
  tbox::Json js;
  std::string cmd;
  if (!tbox::util::json::Parse(text, js) ||
      !tbox::util::json::GetField(js, "cmd", cmd)) {
    LogWarn("[HMI][WEB] Unable to parse WebSocket message: %s", text.c_str());
    return;
  }

  LogDbg("[HMI][WEB] WebSocket command: %s", cmd.c_str());

  if (cmd == "press_start_pause") {
    pressStartPauseButton();
  } else if (cmd == "press_stop") {
    pressStopButton();
  } else if (cmd == "press_power") {
    pressPowerButton();
  } else if (cmd == "save_personalization") {
    savePersonalization();
  } else if (cmd == "use_personalization") {
    usePersonalization();
  } else if (cmd == "press_water_level") {
    pressWaterLevelButton();
  } else if (cmd == "press_mode") {
    pressModeButton();
  } else if (cmd == "toggle_lid") {
    setLidOpen(!is_lid_open_);
  } else if (cmd == "get_state") {
    sendStateTo(token);
  } else {
    LogWarn("[HMI][WEB] Unknown WebSocket command: %s", cmd.c_str());
  }
}

void HmiImpl::startWeb()
{
  auto &http = app_ctx_.http();
  if (!http.isRunning()) {
    LogWarn("[HMI] Web UI disabled: HTTP service unavailable");
    return;
  }

  auto *http_server = http.server();
  http_server->use(
    [this](tbox::http::server::ContextSptr ctx, const tbox::http::server::NextFunc &next) {
      const std::string &path = ctx->req().url.path;

      if (path == "/hmi") {
        ctx->res().status_code = tbox::http::StatusCode::k200_OK;
        ctx->res().headers["Content-Type"] = "text/html; charset=utf-8";
        ctx->res().body = kHmiWebPage;
        return;
      }

      if (path == "/audio/done.wav" || path == "/audio/fault.wav") {
        const std::string &file = (path == "/audio/done.wav") ? audio_done_file_ : audio_fault_file_;
        if (ReadFileContent(file, ctx->res().body)) {
          ctx->res().status_code = tbox::http::StatusCode::k200_OK;
          ctx->res().headers["Content-Type"] = "audio/wav";
        } else {
          ctx->res().status_code = tbox::http::StatusCode::k404_NotFound;
        }
        return;
      }

      next();
    });

  ws_server_ = new tbox::websocket::server::WsServer(ctx().loop());
  if (!ws_server_->initialize(http_server, "/hmi/ws")) {
    LogErr("[HMI] WebSocket server init failed");
    CHECK_DELETE_RESET_OBJ(ws_server_);
    return;
  }

  using namespace std::placeholders;
  ws_server_->setConnectedCallback(std::bind(&HmiImpl::onWsConnected, this, _1));
  ws_server_->setDisconnectedCallback(std::bind(&HmiImpl::onWsDisconnected, this, _1));
  ws_server_->setTextMessageCallback(std::bind(&HmiImpl::onWsTextMessage, this, _1, _2));

  if (!ws_server_->start()) {
    LogErr("[HMI] WebSocket server start failed");
    ws_server_->cleanup();
    CHECK_DELETE_RESET_OBJ(ws_server_);
    return;
  }

  LogDbg("[HMI][WEB] Web control panel URL: http://%s/hmi",
         app_ctx_.config().http_bind.c_str());
}

void HmiImpl::stopWeb()
{
  if (ws_server_ != nullptr) {
    ws_server_->stop();
    ws_server_->cleanup();
    CHECK_DELETE_RESET_OBJ(ws_server_);
  }

  ws_clients_.clear();
}

}
}