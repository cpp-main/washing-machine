/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "util.h"

#include <chrono>
#include <mutex>
#include <thread>

#include <tbox/base/log.h>
#include <tbox/util/fs.h>

namespace hevake {
namespace washing_machine {

bool WriteStringToFileSafety(const std::string &filepath,
                             const std::string &content,
                             bool sync_now)
{
  static std::mutex write_file_lock;
  std::lock_guard<std::mutex> lock(write_file_lock);

  const std::string tmp_filepath = filepath + ".tmp";
  for (int i = 0; i < 3; ++i) {
    if (tbox::util::fs::WriteStringToTextFile(tmp_filepath, content, sync_now) &&
        tbox::util::fs::Rename(tmp_filepath, filepath)) {
      return true;
    }
    LogWarn("[UTIL] Write file '%s' failed, retry: %d", filepath.c_str(), i);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  LogWarn("[UTIL] Write file '%s' failed", filepath.c_str());
  return false;
}

}
}