/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_DB_DATABASE_H
#define WASHING_MACHINE_DB_DATABASE_H

#include "settings.h"

namespace hevake {
namespace washing_machine {
namespace db {

//! 数据存储模块
class Database {
 public:
  virtual Settings& settings() = 0;
};

}
}
}

#endif //WASHING_MACHINE_DB_DATABASE_H