/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_APP_CONTEXT_H
#define WASHING_MACHINE_APP_CONTEXT_H

#include <tbox/main/context.h>

#include "common/fault_code.h"
#include "misc/config.h"
#include "database/database.h"
#include "hmi/hmi.h"
#include "spine/spine.h"
#include "brain/brain.h"
#include "http/http_service.h"
#include "misc/recorder.h"

namespace hevake {
namespace washing_machine {

//! 依赖注入接口，各模块通过它访问其它模块与公共资源
class AppContext {
 public:
  virtual tbox::main::Context& tbox_ctx() = 0;
  virtual const Config& config() const = 0;
  virtual db::Database& database() = 0;
  virtual Hmi& hmi() = 0;
  virtual Spine& spine() = 0;
  virtual Brain& brain() = 0;
  virtual HttpService& http() = 0;
  virtual Recorder& recorder() = 0;

  //! 故障上报接口
  virtual void occurFault(FaultCode code) = 0;
  virtual void solveFault(FaultCode code) = 0;

 protected:
  virtual ~AppContext() { }
};

}
}

#endif //WASHING_MACHINE_APP_CONTEXT_H