/*
 * Copyright (c) 2026 Hevake Lee <hevake@126.com>
 *
 * This file is part of washing_machine.
 * Use of this source code is governed by the MIT license,
 * see the LICENSE file in the project root for full license text.
 */

#include "http_service_impl.h"

#include <tbox/base/defines.h>
#include <tbox/base/json.hpp>
#include <tbox/base/log.h>
#include <tbox/http/server/server.h>
#include <tbox/network/sockaddr.h>
#include <tbox/terminal/helper.h>

#include "home_page.h"

namespace hevake {
namespace washing_machine {

HttpServiceImpl::HttpServiceImpl(AppContext &app_ctx)
  : SubModule("http", app_ctx)
{ }

HttpServiceImpl::~HttpServiceImpl()
{
  teardown();
}

bool HttpServiceImpl::onInit(const tbox::Json &)
{
  initServer();
  initShell();
  return true;
}

bool HttpServiceImpl::onStart()
{
  if (http_server_ == nullptr) {
    LogWarn("[HTTP] Web service is disabled");
    return true;
  }

  if (!http_server_->start()) {
    LogErr("[HTTP] HTTP server start failed: %s", app_ctx_.config().http_bind.c_str());
    teardown();
    return true;
  }

  LogImportant("[HTTP] Web UI: http://%s/", app_ctx_.config().http_bind.c_str());
  return true;
}

void HttpServiceImpl::onStop()
{
  teardown();
}

void HttpServiceImpl::toJson(tbox::Json &js) const
{
  tbox::main::Module::toJson(js);
  js["bind"] = app_ctx_.config().http_bind;
  js["enabled"] = (http_server_ != nullptr);
}

bool HttpServiceImpl::initServer()
{
  const auto &bind = app_ctx_.config().http_bind;
  if (bind.empty()) {
    LogDbg("[HTTP] Web disabled (http_bind is empty)");
    return false;
  }

  auto bind_addr = tbox::network::SockAddr::FromString(bind);
  if (bind_addr.type() != tbox::network::SockAddr::kIPv4) {
    LogErr("[HTTP] Invalid http_bind: %s", bind.c_str());
    return false;
  }

  http_server_ = new tbox::http::server::Server(ctx().loop());
  if (!http_server_->initialize(bind_addr, 2)) {
    LogErr("[HTTP] Bind %s failed", bind.c_str());
    CHECK_DELETE_RESET_OBJ(http_server_);
    return false;
  }

  registerHomePage();
  return true;
}

void HttpServiceImpl::registerHomePage()
{
  http_server_->use(
    [](tbox::http::server::ContextSptr ctx, const tbox::http::server::NextFunc &next) {
      const std::string &path = ctx->req().url.path;

      if (path == "/") {
        ctx->res().status_code = tbox::http::StatusCode::k200_OK;
        ctx->res().headers["Content-Type"] = "text/html; charset=utf-8";
        ctx->res().body = kHomeWebPage;
        return;
      }

      if (path == "/favicon.ico") {
        ctx->res().status_code = tbox::http::StatusCode::k204_NoContent;
        return;
      }

      next();
    });
}

void HttpServiceImpl::teardown()
{
  if (http_server_ == nullptr)
    return;

  http_server_->stop();
  http_server_->cleanup();
  CHECK_DELETE_RESET_OBJ(http_server_);
}

void HttpServiceImpl::initShell()
{
  auto &shell = *ctx().terminal();
  auto parent_node = shell.findNode("/wash");
  auto dir_node = shell.createDirNode();
  shell.mountNode(parent_node, dir_node, name());
  installDumpNode(dir_node);
}

}
}
