/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "hmi_impl.h"

#include <tbox/terminal/helper.h>

namespace hevake {
namespace washing_machine {

void HmiImpl::initShell()
{
  using namespace tbox::terminal;
  auto &shell = *ctx().terminal();

  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  installDumpNode(dir_node);

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { pressWaterLevelButton(); },
      "press water level button, cycle 1~5"
    );
    shell.mountNode(dir_node, func_node, "press_water_level");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { pressModeButton(); },
      "press mode button, cycle normal/quick/spin"
    );
    shell.mountNode(dir_node, func_node, "press_mode");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { pressStartPauseButton(); },
      "press start/pause button"
    );
    shell.mountNode(dir_node, func_node, "press_start_pause");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { pressStopButton(); },
      "press stop button"
    );
    shell.mountNode(dir_node, func_node, "press_stop");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { pressPowerButton(); },
      "press power button (sleep/wake)"
    );
    shell.mountNode(dir_node, func_node, "press_power");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { savePersonalization(); },
      "save current water level and mode as personalization"
    );
    shell.mountNode(dir_node, func_node, "save_personalization");
  }

  {
    auto func_node = shell.createFuncNode(
      [this](const Session&, const Args&) { usePersonalization(); },
      "apply saved personalization settings"
    );
    shell.mountNode(dir_node, func_node, "use_personalization");
  }

  {
    BooleanFuncNodeProfile profile;
    profile.usage = "lid_open <true|false>\r\n";
    profile.help = "open or close the machine lid\r\n";
    profile.get_func = [this] { return is_lid_open_; };
    profile.set_func = [this](bool value) { setLidOpen(value); return true; };
    AddFuncNode(shell, dir_node, "lid_open", profile);
  }
}

}
}