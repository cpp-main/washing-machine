/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "settings_impl.h"

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/base/defines.h>
#include <tbox/event/timer_event.h>
#include <tbox/terminal/helper.h>
#include <tbox/util/fs.h>
#include <tbox/util/json.h>

#include "common/util.h"

namespace hevake {
namespace washing_machine {
namespace db {

SettingsImpl::SettingsImpl(AppContext &app_ctx)
  : SubModule("settings", app_ctx)
  , sync_timer_(app_ctx.tbox_ctx().loop()->newTimerEvent("settings_sync"))
{ }

SettingsImpl::~SettingsImpl()
{
  CHECK_DELETE_RESET_OBJ(sync_timer_);
}

void SettingsImpl::onFillDefaultConfig(tbox::Json &js) const
{
  js["filename"] = "/tmp/washing_machine/settings.json";
}

bool SettingsImpl::onInit(const tbox::Json &js)
{
  tbox::util::json::GetField(js, "filename", filename_);

  if (!filename_.empty()) {
    const std::string dir = tbox::util::fs::Dirname(filename_);
    if (!dir.empty())
      tbox::util::fs::MakeDirectory(dir);
  }

  //! 合并短时间内的多次修改，延迟异步落盘
  sync_timer_->initialize(std::chrono::milliseconds(10), tbox::event::Event::Mode::kOneshot);
  sync_timer_->setCallback([this] { syncToFile(); });

  if (filename_.empty()) {
    LogWarn("[DB][SETTINGS] Storage file not configured, personalization will not be persisted");
  } else if (loadFromFile()) {
    LogDbg("[DB][SETTINGS] Loaded personalization: level %d / %s",
            wash_preference_.water_level, ToString(wash_preference_.mode));
  }

  initShell();
  return true;
}

void SettingsImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["filename"] = filename_;
  js["has_personalization"] = has_wash_preference_;
  if (has_wash_preference_) {
    auto &js_personalization = js["personalization"];
    js_personalization["water_level"] = wash_preference_.water_level;
    js_personalization["mode"] = ToString(wash_preference_.mode);
  }
}

bool SettingsImpl::getWashPreference(WashPreference &preference) const
{
  if (!has_wash_preference_)
    return false;

  preference = wash_preference_;
  return true;
}

bool SettingsImpl::saveWashPreference(const WashPreference &preference)
{
  if (preference.water_level < 1 || preference.water_level > 5) {
    LogErr("[DB][SETTINGS] Invalid water level: %d", preference.water_level);
    return false;
  }

  wash_preference_ = preference;
  has_wash_preference_ = true;

  if (!syncToFileLater()) {
    LogErr("[DB][SETTINGS] Failed to schedule saving personalization: %s", filename_.c_str());
    return false;
  }

  LogDbg("[DB][SETTINGS] Personalization saved: level %d / %s",
          wash_preference_.water_level, ToString(wash_preference_.mode));
  return true;
}

bool SettingsImpl::loadFromFile()
{
  if (filename_.empty())
    return false;

  tbox::Json js;
  if (!tbox::util::json::Load(filename_, js))
    return false;

  int water_level = 0;
  std::string mode_text;
  WashMode mode = WashMode::kNormal;

  if (!tbox::util::json::HasObjectField(js, "personalization")) {
    LogWarn("[DB][SETTINGS] No personalization section in settings file: %s", filename_.c_str());
    return false;
  }

  const auto &js_personalization = js["personalization"];
  if (!tbox::util::json::GetField(js_personalization, "water_level", water_level) ||
      !tbox::util::json::GetField(js_personalization, "mode", mode_text) ||
      water_level < 1 || water_level > 5 ||
      !StringToWashMode(mode_text, mode)) {
    LogWarn("[DB][SETTINGS] Invalid personalization section: %s", filename_.c_str());
    return false;
  }

  wash_preference_.water_level = water_level;
  wash_preference_.mode = mode;
  has_wash_preference_ = true;
  return true;
}

bool SettingsImpl::syncToFileLater()
{
  if (filename_.empty())
    return false;

  sync_timer_->disable();
  return sync_timer_->enable();
}

void SettingsImpl::syncToFile()
{
  if (filename_.empty())
    return;

  //! 个性化设置独立成项，后续可继续增加 language / server / timezone 等
  tbox::Json js;
  auto &js_personalization = js["personalization"];
  js_personalization["water_level"] = wash_preference_.water_level;
  js_personalization["mode"] = ToString(wash_preference_.mode);
  const std::string content = js.dump(2);

  const std::string filepath = filename_;
  ctx().thread_pool()->execute([filepath, content] {
    const std::string dir = tbox::util::fs::Dirname(filepath);
    if (!dir.empty())
      tbox::util::fs::MakeDirectory(dir);

    if (!WriteStringToFileSafety(filepath, content, true))
      LogWarn("[DB][SETTINGS] Async write failed: %s", filepath.c_str());
  });
}

void SettingsImpl::initShell()
{
  using namespace tbox::terminal;
  auto &shell = *ctx().terminal();

  auto parent_node = shell.findNode("/wash/database");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  installDumpNode(dir_node);
}

}
}
}
