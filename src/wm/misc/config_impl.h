/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_CONFIG_IMPL_H
#define WASHING_MACHINE_CONFIG_IMPL_H

#include "config.h"

#include <tbox/main/module.h>
#include <tbox/base/json_fwd.h>

namespace hevake {
namespace washing_machine {

//! 配置加载模块
class ConfigImpl : public tbox::main::Module {
 public:
  explicit ConfigImpl(tbox::main::Context &ctx);

  const Config& get() const { return config_; }

 protected:
  virtual void onFillDefaultConfig(tbox::Json &js) const override;
  virtual bool onInit(const tbox::Json &js) override;
  virtual void toJson(tbox::Json &js) const override;

 protected:
  void initShell();

 private:
  Config config_;
};

}
}

#endif //WASHING_MACHINE_CONFIG_IMPL_H