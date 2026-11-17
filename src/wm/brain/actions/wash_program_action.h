/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_WASH_PROGRAM_ACTION_H
#define WASHING_MACHINE_WASH_PROGRAM_ACTION_H

#include <vector>

#include "../event_action.h"
#include "common/types.h"

namespace tbox {
namespace flow {
class SequenceAction;
}
}

namespace hevake {
namespace washing_machine {

class StepAction;

//! 洗衣程序动作
//! 内部用 SequenceAction 串联各个步骤动作（进水/浸泡/揉洗/排水/脱水）
class WashProgramAction : public EventAction {
 public:
  WashProgramAction(BrainContext &brain_ctx, WashMode mode, int target_water_level);
  virtual ~WashProgramAction();

  virtual uint32_t remainingSecs() const override;
  virtual void toJson(tbox::Json &js) const override;

  //! 当前正在进行的步骤名称
  std::string currentActionName() const;

 protected:
  virtual void onStart() override;
  virtual void onForcePause() override;
  virtual void onRequestPause() override;
  virtual void onResume() override;
  virtual void onForceStop() override;
  virtual void onRequestStop() override;
  virtual void onReset() override;

 private:
  void appendStep(StepAction *step);
  void buildNormalProgram();
  void buildQuickProgram();
  void buildSpinProgram();

 private:
  tbox::flow::SequenceAction *sequence_ = nullptr;
  std::vector<StepAction*> steps_;
  size_t current_index_ = 0;

  WashMode mode_;
  int target_water_level_;
};

}
}

#endif //WASHING_MACHINE_WASH_PROGRAM_ACTION_H