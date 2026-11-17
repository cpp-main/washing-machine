/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_BRAIN_EVENT_ACTION_H
#define WASHING_MACHINE_BRAIN_EVENT_ACTION_H

#include <cstdint>
#include <string>

#include <tbox/flow/actions/event_action.h>

#include "brain_context.h"
#include "event_id.h"

namespace hevake {
namespace washing_machine {

//! brain 中所有动作的基类
//! 统一处理日志与操作记录；
//! 同时派生自 tbox::flow::EventAction，动作运行期间自动订阅 brain 的事件
class EventAction : public tbox::flow::EventAction {
 public:
  EventAction(BrainContext &brain_ctx, const std::string &type, const std::string &record_name);

  virtual uint32_t remainingSecs() const { return 0; }

 protected:
  virtual bool isReady() const override { return true; }

  virtual void onStart() override;
  virtual void onForceStop() override;
  virtual void onRequestStop() override;
  virtual void onForcePause() override;
  virtual void onRequestPause() override;
  virtual void onBlock(const Reason &reason, const Trace &trace) override;
  virtual void onResume() override;
  virtual void onReset() override;
  virtual void onFinished(bool is_succ, const Reason &reason, const Trace &trace) override;
  virtual void onTimeout() override;

  //! 默认不消费任何事件，派生类按需重写
  virtual bool onEvent(tbox::flow::Event event) override { (void)event; return false; }

  virtual bool isAllowPause(Reason &, Trace &) const override { return true; }
  virtual bool isAllowStop(Reason &, Trace &) const override { return true; }

 protected:
  //! 向所有订阅了事件的模块广播事件
  void publishEvent(EventId event_id, const void *extra_data = nullptr);

 protected:
  BrainContext &brain_ctx_;
  std::string record_name_;
};

}
}

#endif //WASHING_MACHINE_BRAIN_EVENT_ACTION_H