/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_SUB_MODULE_H
#define WASHING_MACHINE_SUB_MODULE_H

#include <tbox/main/module.h>

#include "app_context.h"

namespace hevake {
namespace washing_machine {

//! 洗衣机子模块
class SubModule : public tbox::main::Module {
 public:
  explicit SubModule(const std::string &name, AppContext &ctx);

 protected:
  void installDumpNode(tbox::terminal::NodeToken dir_node);

 protected:
  AppContext &app_ctx_;
};

}
}

#endif //WASHING_MACHINE_SUB_MODULE_H