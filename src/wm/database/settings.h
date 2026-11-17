/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_DB_SETTINGS_H
#define WASHING_MACHINE_DB_SETTINGS_H

#include "common/types.h"

namespace hevake {
namespace washing_machine {
namespace db {

//! 设置项接口
class Settings {
 public:
  //! 用户个性化洗衣偏好
  struct WashPreference {
    int water_level = 1;
    WashMode mode = WashMode::kNormal;
  };

 public:
  //! 是否已保存过个性化设置
  virtual bool hasWashPreference() const = 0;

  //! 读取个性化设置，未保存过返回 false
  virtual bool getWashPreference(WashPreference &preference) const = 0;

  //! 保存个性化设置（持久化到文件）
  virtual bool saveWashPreference(const WashPreference &preference) = 0;
};

}
}
}

#endif //WASHING_MACHINE_DB_SETTINGS_H