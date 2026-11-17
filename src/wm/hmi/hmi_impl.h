/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_HMI_IMPL_H
#define WASHING_MACHINE_HMI_IMPL_H

#include <set>
#include <string>

#include <tbox/websocket/server/ws_server.h>

#include "hmi.h"
#include "sub_module.h"

namespace hevake {
namespace washing_machine {

//! 人机交互模块实现
//! 外设状态通过日志记录；按钮与机盖可通过终端命令或网页（HTTP + WebSocket）操作
class HmiImpl : public SubModule,
                public Hmi
{
 public:
  explicit HmiImpl(AppContext &app_ctx, Hmi::Parent &parent);
  virtual ~HmiImpl();

 protected:
  virtual bool onInit(const tbox::Json &js) override;
  virtual bool onStart() override;
  virtual void onStop() override;
  virtual void toJson(tbox::Json &js) const override;

  virtual int waterLevel() const override { return water_level_; }
  virtual WashMode washMode() const override { return mode_; }
  virtual bool isLidOpen() const override { return is_lid_open_; }

  virtual void onWorkStateChanged(WorkState state) override;
  virtual void onRemainingTimeChanged(uint32_t remaining_secs) override;
  virtual void onCurrentActionChanged(const std::string &action) override;
  virtual void onFaultChanged(FaultCode code) override;
  virtual void onPowerModeChanged(PowerMode mode) override;
  virtual void onWorkFinished() override;

 protected:
  void initShell();

  //! 按钮行为（终端命令或网页按钮）
  void pressWaterLevelButton();
  void pressModeButton();
  void pressStartPauseButton();
  void pressStopButton();
  void pressPowerButton();

  //! 面板是否可用（休眠时不可用）
  bool checkPanelAvailable(const char *action);

  //! 机盖开合（终端命令或网页按钮）
  void setLidOpen(bool is_open);

  //! 个性化设置
  void savePersonalization();
  void usePersonalization();

  //! 指示灯与显示器
  void renderWaterLevelLeds();
  void renderModeLeds();
  void renderDisplay();

  //! 网页界面：页面与 WebSocket 注册到 App 的 HTTP 服务
  void startWeb();
  void stopWeb();

  void onWsConnected(const tbox::websocket::server::WsServer::ConnToken &token);
  void onWsDisconnected(const tbox::websocket::server::WsServer::ConnToken &token);
  void onWsTextMessage(const tbox::websocket::server::WsServer::ConnToken &token,
                       std::string &&text);

  void sendStateTo(const tbox::websocket::server::WsServer::ConnToken &token);
  void broadcastState();
  void broadcastBuzzer(const char *kind, const char *audio_url);
  void broadcastNotice(const std::string &text);
  std::string buildStateJson() const;

  //! 蜂鸣器：通过网页播放音频文件
  void playBuzzer(const char *kind);

 private:
  Hmi::Parent &parent_;

  tbox::websocket::server::WsServer *ws_server_ = nullptr;
  std::set<tbox::websocket::server::WsServer::ConnToken> ws_clients_;

  std::string audio_done_file_;
  std::string audio_fault_file_;

  int water_level_ = 1;
  WashMode mode_ = WashMode::kNormal;
  bool is_lid_open_ = false;
  WorkState work_state_ = WorkState::kIdle;
  uint32_t remaining_secs_ = 0;
  FaultCode fault_code_ = FaultCode::kNone;
  PowerMode power_mode_ = PowerMode::kSleep;
  std::string current_action_;  //!< 当前正在进行的动作

  std::string last_display_line_;
};

}
}

#endif //WASHING_MACHINE_HMI_IMPL_H