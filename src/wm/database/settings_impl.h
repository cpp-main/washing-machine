/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_DB_SETTINGS_IMPL_H
#define WASHING_MACHINE_DB_SETTINGS_IMPL_H

#include <string>

#include <tbox/event/forward.h>

#include "settings.h"
#include "sub_module.h"

namespace hevake {
namespace washing_machine {
namespace db {

//! 设置项实现：将用户设置持久化到 JSON 文件
class SettingsImpl : public SubModule,
                     public Settings
{
 public:
  explicit SettingsImpl(AppContext &app_ctx);
  virtual ~SettingsImpl();

  virtual void toJson(tbox::Json &js) const override;

 protected:
  virtual void onFillDefaultConfig(tbox::Json &js) const override;
  virtual bool onInit(const tbox::Json &js) override;

  virtual bool hasWashPreference() const override { return has_wash_preference_; }
  virtual bool getWashPreference(WashPreference &preference) const override;
  virtual bool saveWashPreference(const WashPreference &preference) override;

 private:
  void initShell();

  bool loadFromFile();
  void syncToFile();

  bool syncToFileLater();

 private:
  tbox::event::TimerEvent *sync_timer_ = nullptr;
  std::string filename_;
  bool has_wash_preference_ = false;
  WashPreference wash_preference_;
};

}
}
}

#endif //WASHING_MACHINE_DB_SETTINGS_IMPL_H
