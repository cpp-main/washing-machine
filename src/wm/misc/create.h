/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_CREATE_H
#define WASHING_MACHINE_CREATE_H

#include <tbox/main/module.h>

namespace hevake {
namespace washing_machine {

tbox::main::Module* Create(tbox::main::Context &ctx);

}
}

#endif //WASHING_MACHINE_CREATE_H