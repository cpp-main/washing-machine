/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#ifndef WASHING_MACHINE_HTTP_HTTP_SERVICE_H
#define WASHING_MACHINE_HTTP_HTTP_SERVICE_H

namespace tbox {
namespace http {
namespace server {
class Server;
}
}
}

namespace hevake {
namespace washing_machine {

//! App 级 HTTP 服务接口
//! 各子模块（HMI、Spine）通过它注册页面与 WebSocket
class HttpService {
 public:
  virtual ~HttpService() { }

  //! 服务是否已启动；未配置监听地址或启动失败时为 false
  virtual bool isRunning() const = 0;

  //! 底层 HTTP 服务器；未启用时为 nullptr
  virtual tbox::http::server::Server* server() = 0;
};

}
}

#endif //WASHING_MACHINE_HTTP_HTTP_SERVICE_H