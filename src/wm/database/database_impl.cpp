/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "database_impl.h"

#include <tbox/base/log.h>
#include <tbox/base/json.hpp>
#include <tbox/terminal/helper.h>

#include "settings_impl.h"

namespace hevake {
namespace washing_machine {
namespace db {

DatabaseImpl::DatabaseImpl(AppContext &app_ctx)
  : SubModule("database", app_ctx)
{
  settings_ = new SettingsImpl(app_ctx);
  add(settings_);
}

bool DatabaseImpl::onInit(const tbox::Json &js)
{
  (void)js;
  initShell();
  return true;
}

void DatabaseImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["has_settings"] = (settings_ != nullptr);
}

Settings& DatabaseImpl::settings()
{
  return *settings_;
}

void DatabaseImpl::initShell()
{
  auto &shell = *ctx().terminal();
  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  installDumpNode(dir_node);
}

}
}
}