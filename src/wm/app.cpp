/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "app.h"

#include <tbox/base/log.h>
#include <tbox/base/json.hpp>

#include "hmi/hmi_impl.h"
#include "spine/spine_impl.h"
#include "brain/brain_impl.h"
#include "http/http_service_impl.h"
#include "misc/recorder_impl.h"
#include "misc/config_impl.h"
#include "database/database_impl.h"
#include "common/display_name.h"

namespace hevake {
namespace washing_machine {

App::App(tbox::main::Context &ctx)
  : tbox::main::Module("wash", ctx)
{
  {
    auto config = new ConfigImpl(ctx);
    add(config);
    config_ = config;
  }
  {
    auto recorder = new RecorderImpl(ctx);
    add(recorder);
    recorder_ = recorder;
  }
  {
    auto database = new db::DatabaseImpl(*this);
    add(database);
    database_ = database;
  }
  {
    //! HTTP 服务需先于 HMI / Spine 初始化和启动，供其注册页面与 WebSocket
    auto http = new HttpServiceImpl(*this);
    add(http);
    http_ = http;
  }
  {
    auto hmi = new HmiImpl(*this, *this);
    add(hmi);
    hmi_ = hmi;
  }
  {
    auto spine = new SpineImpl(*this, *this);
    add(spine);
    spine_ = spine;
  }
  {
    auto brain = new BrainImpl(*this, *this);
    add(brain);
    brain_ = brain;
  }
}

bool App::onInit(const tbox::Json &js)
{
  (void)js;
  initShell();
  return true;
}

bool App::onStart()
{
  recorder_->important("== 洗衣机程序启动 ==");
  return true;
}

void App::onStop()
{
  LogDbg("Washing machine simulator stopped");
  recorder_->important("== 洗衣机程序退出 ==");
}

void App::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);

  tbox::Json js_faults = tbox::Json::array();
  for (auto code : faults_)
    js_faults.push_back(static_cast<int>(code));
  js["faults"] = js_faults;
}

void App::initShell()
{
  auto &shell = *ctx().terminal();
  auto dir_node = shell.createDirNode();
  shell.mountNode(shell.rootNode(), dir_node, name());
}

void App::occurFault(FaultCode code)
{
  if (code == FaultCode::kNone)
    return;

  if (!faults_.insert(code).second)
    return;

  LogWarn("[APP] Fault %02d occurred: %s", static_cast<int>(code), ToString(code));
  recorder_->warn(std::string("发生故障 ") + std::to_string(static_cast<int>(code)) + "：" + DisplayName(code));
  hmi_->onFaultChanged(code);
}

void App::solveFault(FaultCode code)
{
  if (faults_.erase(code) == 0)
    return;

  LogDbg("[APP] Fault %02d cleared: %s", static_cast<int>(code), ToString(code));
  recorder_->important(std::string("故障消除 ") + std::to_string(static_cast<int>(code)) + "：" + DisplayName(code));

  FaultCode next = faults_.empty() ? FaultCode::kNone : *faults_.begin();
  hmi_->onFaultChanged(next);
}

void App::on_Hmi_startPausePressed()
{
  brain_->onStartPausePressed();
}

void App::on_Hmi_stopPressed()
{
  brain_->onStopPressed();
}

void App::on_Hmi_powerPressed()
{
  brain_->onPowerPressed();
}

void App::on_Hmi_userActivity()
{
  brain_->onUserActivity();
}

const Config& App::config() const
{
  return config_->get();
}

void App::on_Hmi_lidStatusChanged(bool is_open)
{
  LogInfo("[APP] HMI lid status: %s", is_open ? "open" : "closed");
  brain_->onLidStatusChanged(is_open);
}

void App::on_Spine_waterLevelChanged(int level)
{
  brain_->onWaterLevelChanged(level);
}

void App::on_Spine_drumRotationChanged(bool is_rotating)
{
  brain_->onDrumRotationChanged(is_rotating);
}

void App::on_Brain_workStateChanged(WorkState state)
{
  hmi_->onWorkStateChanged(state);
}

void App::on_Brain_remainingTimeChanged(uint32_t remaining_secs)
{
  hmi_->onRemainingTimeChanged(remaining_secs);
}

void App::on_Brain_currentActionChanged(const std::string &action)
{
  hmi_->onCurrentActionChanged(action);
}

void App::on_Brain_powerModeChanged(PowerMode mode)
{
  hmi_->onPowerModeChanged(mode);
}

void App::on_Brain_workFinished(WashMode mode)
{
  LogDbg("%s program finished", ToString(mode));
  recorder_->important(std::string(DisplayName(mode)) + "程序结束");
  hmi_->onWorkFinished();
}

}
}