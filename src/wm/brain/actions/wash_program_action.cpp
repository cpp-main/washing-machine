/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "wash_program_action.h"

#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/base/defines.h>
#include <tbox/flow/actions/sequence_action.h>

#include "fill_action.h"
#include "soak_action.h"
#include "wash_action.h"
#include "drain_action.h"
#include "spin_action.h"

namespace hevake {
namespace washing_machine {

WashProgramAction::WashProgramAction(BrainContext &brain_ctx, WashMode mode, int target_water_level)
  : EventAction(brain_ctx, "WashProgram", "洗衣程序动作")
  , mode_(mode)
  , target_water_level_(target_water_level)
{
  sequence_ = new tbox::flow::SequenceAction(*brain_ctx.tbox_ctx().loop(),
                                             tbox::flow::SequenceAction::Mode::kAnyFail);
  sequence_->set_label("wash_sequence");
  sequence_->setParent(this);

  sequence_->setFinishCallback(
    [this](bool is_succ, const Reason &reason, const Trace &trace) {
      finish(is_succ, reason, trace);
    });
  sequence_->setBlockCallback(
    [this](const Reason &reason, const Trace &trace) {
      block(reason, trace);
    });

  switch (mode_) {
    case WashMode::kNormal: buildNormalProgram(); break;
    case WashMode::kQuick:  buildQuickProgram();  break;
    case WashMode::kSpin:   buildSpinProgram();   break;
  }
}

WashProgramAction::~WashProgramAction()
{
  CHECK_DELETE_RESET_OBJ(sequence_);
}

void WashProgramAction::appendStep(StepAction *step)
{
  const size_t index = steps_.size();
  step->on_started = [this, index] { current_index_ = index; };
  sequence_->addChild(step);
  steps_.push_back(step);
}

void WashProgramAction::buildNormalProgram()
{
  //! 放水；浸泡10分；揉洗10分；排水；进水；揉洗5分；排水；脱水5分；
  //! 进水；揉洗5分；排水；脱水10分
  appendStep(new FillAction(brain_ctx_, target_water_level_));
  appendStep(new SoakAction(brain_ctx_, 600));
  appendStep(new WashAction(brain_ctx_, 600));
  appendStep(new DrainAction(brain_ctx_));
  appendStep(new FillAction(brain_ctx_, target_water_level_));
  appendStep(new WashAction(brain_ctx_, 300));
  appendStep(new DrainAction(brain_ctx_));
  appendStep(new SpinAction(brain_ctx_, 300));
  appendStep(new FillAction(brain_ctx_, target_water_level_));
  appendStep(new WashAction(brain_ctx_, 300));
  appendStep(new DrainAction(brain_ctx_));
  appendStep(new SpinAction(brain_ctx_, 600));
}

void WashProgramAction::buildQuickProgram()
{
  //! 放水；揉洗5分；排水；脱水2分；进水；揉洗2分；排水；脱水5分
  appendStep(new FillAction(brain_ctx_, target_water_level_));
  appendStep(new WashAction(brain_ctx_, 300));
  appendStep(new DrainAction(brain_ctx_));
  appendStep(new SpinAction(brain_ctx_, 120));
  appendStep(new FillAction(brain_ctx_, target_water_level_));
  appendStep(new WashAction(brain_ctx_, 120));
  appendStep(new DrainAction(brain_ctx_));
  appendStep(new SpinAction(brain_ctx_, 300));
}

void WashProgramAction::buildSpinProgram()
{
  //! 排水；脱水10分
  appendStep(new SpinAction(brain_ctx_, 600));
}

uint32_t WashProgramAction::remainingSecs() const
{
  if (steps_.empty() || current_index_ >= steps_.size())
    return 0;

  uint64_t total_secs = steps_[current_index_]->remainingSecs();
  for (size_t i = current_index_ + 1; i < steps_.size(); ++i)
    total_secs += steps_[i]->plannedSecs();

  return static_cast<uint32_t>(total_secs);
}

std::string WashProgramAction::currentActionName() const
{
  if (steps_.empty() || current_index_ >= steps_.size())
    return "";
  return steps_[current_index_]->actionName();
}

void WashProgramAction::toJson(tbox::Json &js) const
{
  EventAction::toJson(js);
  js["mode"] = ToString(mode_);
  js["target_water_level"] = target_water_level_;
  js["current_step"] = static_cast<int>(current_index_);
  js["step_count"] = static_cast<int>(steps_.size());
  js["remaining_secs"] = remainingSecs();

  if (sequence_ != nullptr)
    sequence_->toJson(js["sequence"]);
}

void WashProgramAction::onStart()
{
  EventAction::onStart();
  sequence_->start();
}

void WashProgramAction::onForcePause()
{
  sequence_->forcePause();
  EventAction::onForcePause();
}

void WashProgramAction::onRequestPause()
{
  sequence_->requestPause();
  EventAction::onRequestPause();
}

void WashProgramAction::onResume()
{
  EventAction::onResume();
  sequence_->resume();
}

void WashProgramAction::onForceStop()
{
  sequence_->forceStop();
  EventAction::onForceStop();
}

void WashProgramAction::onRequestStop()
{
  sequence_->requestStop();
  EventAction::onRequestStop();
}

void WashProgramAction::onReset()
{
  sequence_->reset();
  current_index_ = 0;
  EventAction::onReset();
}

}
}
