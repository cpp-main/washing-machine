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