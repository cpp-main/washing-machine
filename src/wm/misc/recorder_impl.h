/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_RECORDER_IMPL_H
#define WASHING_MACHINE_RECORDER_IMPL_H

#include "recorder.h"

#include <tbox/main/module.h>
#include <tbox/eventx/work_thread.h>
#include <tbox/base/json_fwd.h>

namespace hevake {
namespace washing_machine {

//! 文件记录器
//! 写文件的操作放到独立工作线程执行，避免阻塞事件循环
class RecorderImpl : public tbox::main::Module,
                     public Recorder
{
 public:
  explicit RecorderImpl(tbox::main::Context &ctx);

 protected:
  virtual void onFillDefaultConfig(tbox::Json &js) const override;
  virtual bool onInit(const tbox::Json &js) override;
  virtual void onCleanup() override;
  virtual void toJson(tbox::Json &js) const override;

  virtual void error(const std::string &text) override;
  virtual void warn(const std::string &text) override;
  virtual void important(const std::string &text) override;
  virtual void info(const std::string &text) override;
  virtual void debug(const std::string &text) override;

  void write(int level, const std::string &text);

 private:
  tbox::eventx::WorkThread worker_;
  std::string filename_;
  bool is_enabled_ = false;
};

}
}

#endif //WASHING_MACHINE_RECORDER_IMPL_H