/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_HTTP_HTTP_SERVICE_IMPL_H
#define WASHING_MACHINE_HTTP_HTTP_SERVICE_IMPL_H

#include <tbox/http/server/types.h>

#include "http_service.h"
#include "sub_module.h"

namespace tbox {
namespace http {
namespace server {
class Server;
}
}
}

namespace hevake {
namespace washing_machine {

//! App 级 HTTP 服务实现
//! 负责监听端口、提供主页，并为 HMI / Spine 提供底层 HTTP 服务器
class HttpServiceImpl : public SubModule,
                        public HttpService
{
 public:
  explicit HttpServiceImpl(AppContext &app_ctx);
  virtual ~HttpServiceImpl();

 protected:
  virtual bool onInit(const tbox::Json &) override;
  virtual bool onStart() override;
  virtual void onStop() override;
  virtual void toJson(tbox::Json &js) const override;

  virtual bool isRunning() const override { return http_server_ != nullptr; }
  virtual tbox::http::server::Server* server() override { return http_server_; }

 protected:
  void initShell();
  bool initServer();
  void registerHomePage();
  void teardown();

 private:
  tbox::http::server::Server *http_server_ = nullptr;
};

}
}

#endif //WASHING_MACHINE_HTTP_HTTP_SERVICE_IMPL_H
