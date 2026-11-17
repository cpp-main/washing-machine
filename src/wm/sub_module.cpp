/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "sub_module.h"

#include <tbox/base/json.hpp>
#include <tbox/util/string.h>

namespace hevake {
namespace washing_machine {

SubModule::SubModule(const std::string &name, AppContext &ctx)
  : tbox::main::Module(name, ctx.tbox_ctx())
  , app_ctx_(ctx)
{ }

void SubModule::installDumpNode(tbox::terminal::NodeToken dir_node)
{
  auto &shell = *ctx().terminal();
  auto func_node = shell.createFuncNode(
    [this](const tbox::terminal::Session &s, const tbox::terminal::Args) {
      tbox::Json js;
      toJson(js);
      auto js_str = js.dump(2);
      tbox::util::string::Replace(js_str, "\n", "\r\n");
      s.send(js_str);
      s.send("\r\n");
    },
    "dump as json"
  );
  shell.mountNode(dir_node, func_node, "dump");
}

}
}