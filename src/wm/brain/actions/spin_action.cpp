#include "spin_action.h"

#include <tbox/base/defines.h>
#include <tbox/base/log.h>

#include "motor_action.h"

namespace hevake {
namespace washing_machine {

SpinAction::SpinAction(BrainContext &brain_ctx, uint32_t duration_sec)
  : StepAction(brain_ctx, "Spin", "脱水动作", duration_sec)
{
  motor_ = new MotorAction(brain_ctx, MotorSpeed::kFast, MotorDirection::kForward,
                           duration_sec);
  motor_->setBlockCallback(
    [this](const Reason &reason, const Trace &trace) {
      block(reason, trace);
    });
}

SpinAction::~SpinAction()
{
  CHECK_DELETE_RESET_OBJ(motor_);
}

void SpinAction::startDevices()
{
  auto &spine = brain_ctx_.spine();
  spine.setInletValve(Valve::kClose);
  //! 脱水过程中排水阀保持打开，便于排出残余水
  spine.setDrainValve(Valve::kOpen);

  motor_->reset();
  motor_->start();
  LogDbg("[BRAIN][SPIN] Starting spin for %u seconds (drain valve open)", planned_secs_);
}

void SpinAction::stopDevices()
{
  if (motor_ != nullptr)
    motor_->forceStop();
  brain_ctx_.spine().setDrainValve(Valve::kClose);
}

}
}