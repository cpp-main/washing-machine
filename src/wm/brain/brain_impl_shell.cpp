/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "brain_impl.h"

#include <tbox/flow/to_graphviz.h>
#include <tbox/terminal/helper.h>

#include "actions/wash_program_action.h"

namespace hevake {
namespace washing_machine {

void BrainImpl::initShell()
{
  using namespace tbox::terminal;
  auto &shell = *ctx().terminal();

  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  installDumpNode(dir_node);

  {
    auto func_node = shell.createFuncNode(
      [this](const Session &s, const Args&) {
        s.send(tbox::flow::ToGraphviz(main_sm_));
      },
      "dump main state machine as graphviz"
    );
    shell.mountNode(dir_node, func_node, "graphviz_sm");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session &s, const Args&) {
        if (work_action_ != nullptr)
          s.send(tbox::flow::ToGraphviz(work_action_));
        else
          s.send("no work action\r\n");
      },
      "dump current wash program action as graphviz"
    );
    shell.mountNode(dir_node, func_node, "graphviz_work");
  }
}

}
}