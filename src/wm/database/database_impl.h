/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_DB_DATABASE_IMPL_H
#define WASHING_MACHINE_DB_DATABASE_IMPL_H

#include "database.h"
#include "sub_module.h"

namespace hevake {
namespace washing_machine {
namespace db {

class SettingsImpl;

//! 数据存储模块实现
class DatabaseImpl : public SubModule,
                     public Database
{
 public:
  explicit DatabaseImpl(AppContext &app_ctx);

 protected:
  virtual bool onInit(const tbox::Json &js) override;
  virtual void toJson(tbox::Json &js) const override;

  virtual Settings& settings() override;

 protected:
  void initShell();

 private:
  SettingsImpl *settings_ = nullptr;
};

}
}
}

#endif //WASHING_MACHINE_DB_DATABASE_IMPL_H