/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_APP_H
#define WASHING_MACHINE_APP_H

#include <set>

#include <tbox/main/module.h>

#include "app_context.h"

namespace hevake {
namespace washing_machine {

//! 洗衣机主程序
//! 负责创建各子模块，并在模块之间转发事件
class App : public tbox::main::Module,
            public AppContext,
            public Hmi::Parent,
            public Spine::Parent,
            public Brain::Parent
{
 public:
  explicit App(tbox::main::Context &ctx);

 public:
  virtual bool onInit(const tbox::Json &js) override;
  virtual bool onStart() override;
  virtual void onStop() override;
  virtual void toJson(tbox::Json &js) const override;

 protected:
  virtual tbox::main::Context& tbox_ctx() override { return ctx(); }
  virtual const Config& config() const override;
  virtual db::Database& database() override { return *database_; }
  virtual Hmi& hmi() override { return *hmi_; }
  virtual Spine& spine() override { return *spine_; }
  virtual Brain& brain() override { return *brain_; }
  virtual HttpService& http() override { return *http_; }
  virtual Recorder& recorder() override { return *recorder_; }

  virtual void occurFault(FaultCode code) override;
  virtual void solveFault(FaultCode code) override;

  //! Hmi 上报
  virtual void on_Hmi_startPausePressed() override;
  virtual void on_Hmi_stopPressed() override;
  virtual void on_Hmi_powerPressed() override;
  virtual void on_Hmi_userActivity() override;
  virtual void on_Hmi_lidStatusChanged(bool is_open) override;

  //! Spine 上报
  virtual void on_Spine_waterLevelChanged(int level) override;
  virtual void on_Spine_drumRotationChanged(bool is_rotating) override;

  //! Brain 上报
  virtual void on_Brain_workStateChanged(WorkState state) override;
  virtual void on_Brain_remainingTimeChanged(uint32_t remaining_secs) override;
  virtual void on_Brain_currentActionChanged(const std::string &action) override;
  virtual void on_Brain_powerModeChanged(PowerMode mode) override;
  virtual void on_Brain_workFinished(WashMode mode) override;

 protected:
  void initShell();

 private:
  class ConfigImpl *config_ = nullptr;
  Recorder *recorder_ = nullptr;
  db::Database *database_ = nullptr;
  Hmi *hmi_ = nullptr;
  Spine *spine_ = nullptr;
  Brain *brain_ = nullptr;
  HttpService *http_ = nullptr;

  std::set<FaultCode> faults_;
};

}
}

#endif //WASHING_MACHINE_APP_H