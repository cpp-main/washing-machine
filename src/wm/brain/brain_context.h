/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_BRAIN_CONTEXT_H
#define WASHING_MACHINE_BRAIN_CONTEXT_H

#include <tbox/main/context.h>
#include <tbox/flow/event.h>
#include <tbox/flow/state_machine.h>
#include <tbox/flow/event_publisher.h>

#include "event_id.h"
#include "app_context.h"
#include "spine/spine.h"
#include "hmi/hmi.h"
#include "misc/config.h"
#include "misc/recorder.h"

namespace hevake {
namespace washing_machine {

using TboxSM    = tbox::flow::StateMachine;
using TboxEvent = tbox::flow::Event;
using TboxEventPublisher = tbox::flow::EventPublisher;

//! brain 内部上下文：供 brain 内部的动作访问外部模块与事件总线
//! 由 BrainImpl 实现，动作只依赖本接口
class BrainContext {
 public:
  virtual tbox::main::Context& tbox_ctx() = 0;
  virtual AppContext& app_ctx() = 0;
  virtual Recorder& recorder() = 0;
  virtual Spine& spine() = 0;
  virtual Hmi& hmi() = 0;
  virtual const Config& config() const = 0;

 public:
  virtual void publishEvent(EventId event_id, const void *extra_data = nullptr) = 0;
  virtual tbox::flow::EventPublisher& event_publisher() = 0;
};

}
}

#endif //WASHING_MACHINE_BRAIN_CONTEXT_H