/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "spine_impl.h"

#include <tbox/terminal/helper.h>

namespace hevake {
namespace washing_machine {

void SpineImpl::initShell()
{
  using namespace tbox::terminal;
  auto &shell = *ctx().terminal();

  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());

  installDumpNode(dir_node);

  auto sim_node = AddDirNode(shell, dir_node, "sim", "hardware simulation");

  {
    BooleanFuncNodeProfile profile;
    profile.usage = "motor_error <true|false>\r\n";
    profile.help = "simulate motor error, motor won't rotate\r\n";
    profile.get_func = [this] { return sim_motor_error_; };
    profile.set_func = [this](bool value) { setSimMotorError(value); return true; };
    AddFuncNode(shell, sim_node, "motor_error", profile);
  }

  {
    BooleanFuncNodeProfile profile;
    profile.usage = "inlet_error <true|false>\r\n";
    profile.help = "simulate inlet blocked, water level won't rise\r\n";
    profile.get_func = [this] { return sim_inlet_error_; };
    profile.set_func = [this](bool value) { setSimInletError(value); return true; };
    AddFuncNode(shell, sim_node, "inlet_error", profile);
  }

  {
    BooleanFuncNodeProfile profile;
    profile.usage = "drain_error <true|false>\r\n";
    profile.help = "simulate drain blocked, water level won't drop\r\n";
    profile.get_func = [this] { return sim_drain_error_; };
    profile.set_func = [this](bool value) { setSimDrainError(value); return true; };
    AddFuncNode(shell, sim_node, "drain_error", profile);
  }

  {
    IntegerFuncNodeProfile profile;
    profile.usage = "water_level <0~5>\r\n";
    profile.help = "directly set water level sensor\r\n";
    profile.min_value = 0;
    profile.max_value = 5;
    profile.get_func = [this] { return water_level_; };
    profile.set_func = [this](int value) { setSimWaterLevel(value); return true; };
    AddFuncNode(shell, sim_node, "water_level", profile);
  }
}

}
}