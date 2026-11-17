/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include <string>

namespace tbox {
namespace main {

std::string GetAppBuildTime()
{
  return __DATE__ " " __TIME__;
}

}
}