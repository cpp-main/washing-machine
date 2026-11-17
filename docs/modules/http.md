# http 模块

源码：`src/wm/http/http_service.h`、`http_service_impl.h/.cpp`、`home_page.h/.cpp`

## 1. 设计动机

网页服务原先由 HMI 私有创建。随着外设页面 `/spine` 的加入，同一端口需要同时承载：

- 主页 `/`
- HMI 页面 `/hmi` 与 WebSocket `/hmi/ws`
- 外设页面 `/spine` 与 WebSocket `/spine/ws`
- 音频文件 `/audio/*.wav`

因此把 **HTTP 服务器**上移到 App 级模块 `http`，其他模块只负责注册自己的页面与 WebSocket。这样可以保证：

- 只监听一个端口；
- 页面与 WebSocket 生命周期统一；
- HMI/Spine 不需要了解 HTTP 服务器的创建、绑定与失败处理。

## 2. 接口

```cpp
class HttpService {
 public:
  virtual ~HttpService() { }
  virtual bool isRunning() const = 0;
  virtual tbox::http::server::Server* server() = 0;  // 未启用/失败时为 nullptr
};
```

- `isRunning()`：服务器是否存在（创建并完成 `initialize`）；
- `server()`：底层 `tbox::http::server::Server*`，供模块调用 `use()` 注册中间件、供 `WsServer::initialize()` 关联。
- `AppContext::http()` 返回该接口，HMI/Spine 通过它注册资源。

## 3. HttpServiceImpl 生命周期

| 阶段 | 行为 |
|------|------|
| 构造 | `SubModule("http", app_ctx)`，无服务器 |
| `onInit` | 读取 `http_bind`，创建 `Server` 并 `initialize(bind, backlog=2)`；注册主页；注册 `/wash/http` dump 节点 |
| `onStart` | `http_server_->start()` 开始监听；失败则清理并只记录错误 |
| `onStop` | `stop()` → `cleanup()` → 删除服务器 |
| 析构 | 再次调用 `teardown()`，幂等 |

失败策略：`onInit/onStart` **始终返回 true**。若把 HTTP 绑定失败当作致命错误，会影响整个 App（tbox 的 required 子模块会中止启动）。因此本程序选择“网页不可用但终端与业务继续运行”：

- `http_bind` 为空：日志 `[HTTP] Web disabled (http_bind is empty)`；
- 地址非法（非 IPv4）：日志 `Invalid http_bind`；
- 端口被占用/绑定失败：日志 `Bind ... failed`；
- HMI/Spine 在 `onStart` 中检测到 `!isRunning()` 会打印跳过日志，不注册页面/WS。

## 4. 主页与中间件链

`HttpServiceImpl::registerHomePage()` 通过 `Server::use()` 注册第一个中间件：

```cpp
if (path == "/")             → 返回 kHomeWebPage（text/html）
if (path == "/favicon.ico")  → 204
else                         → next()
```

主页 `kHomeWebPage` 是一个纯静态 HTML，两张卡片分别跳转 `/hmi` 与 `/spine`。

tbox HTTP 服务器的处理模型：

- `use()` 按注册顺序追加中间件；请求按顺序执行；
- 中间件不调用 `next()` 就会截断后续中间件；
- 因此每个页面处理器都必须对“不匹配的路径”调用 `next()`。

最终请求链（启动后的注册顺序）：

```text
请求
 ├─ http:     / 与 /favicon.ico
 ├─ hmi:      /hmi、/audio/done.wav、/audio/fault.wav
 ├─ hmi-ws:   /hmi/ws（WebSocket 升级，匹配时接管连接）
 ├─ spine:    /spine
 └─ spine-ws: /spine/ws（WebSocket 升级，匹配时接管连接）
未匹配 → 404
```

WebSocket 相关说明：

- `WsServer::initialize(server, path)` 只记录路径，不注册中间件；
- `WsServer::start()` 才调用 `server->use(this)`，`stop()` 时 `unuse()`；
- 路径不以 `/` 结尾时按**精确路径**匹配，所以使用 `/hmi/ws`、`/spine/ws`；
- 普通 HTTP 请求打到 WS 路径、或升级请求打到其他路径时，WsServer 会调用 `next()` 放行。

## 5. 页面路由注册时机

- 主页由 `http` 模块在 `onInit` 注册；
- HMI/Spine 在各自的 `onStart` 中注册页面与启动 WebSocket。

tbox main 的启动顺序保证 `http.onStart()` 先于 `hmi/spine.onStart()`，因此监听套接字已打开；而事件循环在全部 `onStart` 完成后才处理请求，不存在实际竞态。

## 6. 页面与协议

页面地址、HMI/外设 WebSocket 消息格式见 [web-api.md](../web-api.md)。

## 7. 诊断

| 命令 | 说明 |
|------|------|
| `/wash/http/dump` | 输出 `bind` 与 `enabled` |

运行日志中 `[HTTP] Web UI: http://<bind>/` 表示服务已启动。