/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "event_action.h"

#include <tbox/base/log.h>

namespace hevake {
namespace washing_machine {

EventAction::EventAction(BrainContext &brain_ctx, const std::string &type, const std::string &record_name)
  : tbox::flow::EventAction(*brain_ctx.tbox_ctx().loop(), type, brain_ctx.event_publisher())
  , brain_ctx_(brain_ctx)
  , record_name_(record_name)
{ }

void EventAction::onStart()
{
  LogDbg("start action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("开始 [" + record_name_ + ']');
  tbox::flow::EventAction::onStart();
}

void EventAction::onForceStop()
{
  LogDbg("force stop action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("停止 [" + record_name_ + ']');
  tbox::flow::EventAction::onForceStop();
}

void EventAction::onRequestStop()
{
  LogDbg("request stop action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("停止 [" + record_name_ + ']');
  tbox::flow::EventAction::onRequestStop();
}

void EventAction::onForcePause()
{
  LogDbg("force pause action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("暂停 [" + record_name_ + ']');
  tbox::flow::EventAction::onForcePause();
}

void EventAction::onRequestPause()
{
  LogDbg("request pause action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("暂停 [" + record_name_ + ']');
  tbox::flow::EventAction::onRequestPause();
}

void EventAction::onBlock(const Reason &reason, const Trace &trace)
{
  LogNotice("block action: %d:%s(%s), reason: %d, %s",
            id(), type().c_str(), label().c_str(), reason.code, reason.message.c_str());
  brain_ctx_.recorder().warn("[" + record_name_ + "] 阻塞，原因：" + std::to_string(reason.code));
  tbox::flow::EventAction::onBlock(reason, trace);
}

void EventAction::onResume()
{
  LogDbg("resume action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().debug("恢复 [" + record_name_ + ']');
  tbox::flow::EventAction::onResume();
}

void EventAction::onReset()
{
  LogDbg("reset action: %d:%s(%s)", id(), type().c_str(), label().c_str());
  tbox::flow::EventAction::onReset();
}

void EventAction::onFinished(bool is_succ, const Reason &reason, const Trace &trace)
{
  if (is_succ) {
    LogDbg("action finished: %d:%s(%s) succ", id(), type().c_str(), label().c_str());
    brain_ctx_.recorder().debug("[" + record_name_ + "] 成功");
  } else {
    LogWarn("action finished: %d:%s(%s) fail, reason: %d, %s",
              id(), type().c_str(), label().c_str(), reason.code, reason.message.c_str());
    brain_ctx_.recorder().warn("[" + record_name_ + "] 失败，原因：" + std::to_string(reason.code));
  }

  tbox::flow::EventAction::onFinished(is_succ, reason, trace);
}

void EventAction::onTimeout()
{
  LogWarn("action timeout: %d:%s(%s)", id(), type().c_str(), label().c_str());
  brain_ctx_.recorder().warn("[" + record_name_ + "] 超时");
  tbox::flow::EventAction::onTimeout();
}

void EventAction::publishEvent(EventId event_id, const void *extra_data)
{
  brain_ctx_.publishEvent(event_id, extra_data);
}

}
}