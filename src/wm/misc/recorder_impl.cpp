/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "recorder_impl.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sstream>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/util/fs.h>
#include <tbox/util/json.h>

namespace hevake {
namespace washing_machine {

namespace {
const char kLevelName[] = "EWIID";
const int kLevelColor[] = {91, 93, 95, 32, 36};
const int kTimestampSize = 40;

void GetCurrentTimeString(const struct timeval &tv, char *timestamp, size_t size)
{
  time_t sec = tv.tv_sec;
  struct tm tm;
  localtime_r(&sec, &tm);

  char datetime[20];
  strftime(datetime, sizeof(datetime), "%Y-%m-%d %H:%M:%S", &tm);
  snprintf(timestamp, size, "%s.%06lu", datetime, tv.tv_usec);
}

void WriteRecord(const std::string &filename, const struct timeval &tv,
                 int level, const std::string &text)
{
  const std::string dir = tbox::util::fs::Dirname(filename);
  if (!dir.empty())
    tbox::util::fs::MakeDirectory(dir);

  char timestamp[kTimestampSize];
  GetCurrentTimeString(tv, timestamp, sizeof(timestamp));

  std::ostringstream oss;
  oss << "\033[" << kLevelColor[level] << "m" << kLevelName[level] << ' '
      << timestamp << " " << text << "\033[0m" << std::endl;
  const std::string context = oss.str();

  //! 使用 O_DSYNC，保证写完后即使立即断电，内容也不会丢失
  int fd = ::open(filename.c_str(), O_CREAT | O_WRONLY | O_APPEND | O_DSYNC,
                  S_IRUSR | S_IWUSR);
  if (fd < 0) {
    LogErr("open file %s fail, error: %s", filename.c_str(), strerror(errno));
    return;
  }

  auto write_size = ::write(fd, context.c_str(), context.size());
  (void)write_size;
  ::close(fd);
}
}

RecorderImpl::RecorderImpl(tbox::main::Context &ctx)
  : tbox::main::Module("recorder", ctx)
  , worker_(ctx.loop())
{ }

void RecorderImpl::onFillDefaultConfig(tbox::Json &js) const
{
  js["filename"] = "/tmp/washing_machine/wash_record.log";
}

bool RecorderImpl::onInit(const tbox::Json &js)
{
  tbox::util::json::GetField(js, "filename", filename_);
  is_enabled_ = !filename_.empty();
  if (is_enabled_)
    LogDbg("[RECORDER] Operation record file: %s", filename_.c_str());
  else
    LogDbg("[RECORDER] No file path configured, operation recording disabled");
  return true;
}

void RecorderImpl::onCleanup()
{
  worker_.cleanup();
}

void RecorderImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["filename"] = filename_;
  js["is_enabled"] = is_enabled_;
}

void RecorderImpl::write(int level, const std::string &text)
{
  if (!is_enabled_ || level < 0 || level > 4)
    return;

  struct timeval tv;
  struct timezone tz;
  gettimeofday(&tv, &tz);

  const std::string filename = filename_;
  worker_.execute([tv, level, filename, text] {
    WriteRecord(filename, tv, level, text);
  });
}

void RecorderImpl::error(const std::string &text)
{
  write(0, text);
}

void RecorderImpl::warn(const std::string &text)
{
  write(1, text);
}

void RecorderImpl::important(const std::string &text)
{
  write(2, text);
}

void RecorderImpl::info(const std::string &text)
{
  write(3, text);
}

void RecorderImpl::debug(const std::string &text)
{
  write(4, text);
}

}
}