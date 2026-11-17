# 代码结构与构建

## 1. 目录树

```text
washing_machine/
├── LICENSE
├── README.md
├── docs/                          # 本文档目录
├── config/
│   └── default.conf               # tbox main 配置：日志、telnetd、wash.*
├── res/audio/
│   ├── done.wav                   # 完成提示音
│   └── fault.wav                  # 故障提示音
├── tools/gen_audio.py             # 重新生成提示音
├── run.sh                         # 构建并运行（使用 config/default.conf）
└── src/
    ├── Makefile                   # 链接可执行文件 washing_machine
    ├── apps.cpp                   # tbox main 的 App 注册入口
    ├── build_time.cpp             # 构建时间（每次 make 重新编译）
    └── wm/
        ├── Makefile               # 编译 libwm.a（显式 OBJECTS 列表）
        ├── app.h/.cpp             # App：模块装配、AppContext 实现、Parent 转发、故障集合
        ├── app_context.h          # 依赖注入接口
        ├── sub_module.h/.cpp      # 子模块基类：持有 AppContext，提供 dump 节点
        ├── http/
        │   ├── http_service.h          # HttpService 接口
        │   ├── http_service_impl.h/.cpp# App 级 HTTP 服务模块
        │   └── home_page.h/.cpp        # 内嵌主页
        ├── misc/
        │   ├── create.h/.cpp           # 工厂函数 Create(ctx)
        │   ├── config.h                # Config 数据结构
        │   ├── config_impl.h/.cpp      # 配置加载模块
        │   ├── recorder.h              # Recorder 接口
        │   └── recorder_impl.h/.cpp    # 异步文件记录器
        ├── database/
        │   ├── database.h              # Database 接口
        │   ├── database_impl.h/.cpp    # database 模块
        │   ├── settings.h              # Settings 接口
        │   └── settings_impl.h/.cpp    # 个性化设置持久化
        ├── common/
        │   ├── types.h/.cpp            # WashMode / WorkState / PowerMode
        │   ├── fault_code.h/.cpp       # FaultCode
        │   ├── display_name.h/.cpp     # 英文标识 → 中文显示
        │   └── util.h/.cpp             # WriteStringToFileSafety
        ├── hmi/
        │   ├── hmi.h                   # Hmi 接口 + Parent
        │   ├── hmi_impl.h/.cpp         # 面板状态、显示、蜂鸣器、WebSocket
        │   ├── hmi_impl_shell.cpp      # 按钮/机盖终端命令
        │   └── web_page.h/.cpp         # /hmi 页面
        ├── spine/
        │   ├── spine.h                 # Spine 接口（传感器/执行器）
        │   ├── spine_impl.h/.cpp       # 仿真时钟、水位/电机模型
        │   ├── spine_impl_shell.cpp    # sim/* 终端命令
        │   ├── spine_page.h/.cpp       # /spine 页面
        │   └── spine_web.cpp           # /spine/ws 与状态推送
        └── brain/
            ├── brain.h                 # Brain 接口 + Parent
            ├── brain_context.h         # 动作依赖的 brain 内部上下文
            ├── brain_impl.h/.cpp       # 工作控制、故障、电源、定时上报
            ├── brain_impl_event.cpp    # 外部事件回调
            ├── brain_impl_sm.cpp       # 状态机初始化/路由/handler
            ├── brain_impl_shell.cpp    # dump/graphviz 命令
            ├── sm_funcs.h              # SmCheck/SmAction/SmHandler 与结构体
            ├── event_id.h/.cpp         # MainState / EventId
            ├── event_action.h/.cpp     # 动作基类（日志+记录+事件订阅）
            └── actions/
                ├── step_action.h/.cpp          # 步骤基类（一次性时长定时器）
                ├── fill_action.h/.cpp          # 进水
                ├── drain_action.h/.cpp         # 排水
                ├── soak_action.h/.cpp          # 浸泡 + 定时搅动
                ├── motor_action.h/.cpp         # 电机
                ├── wash_action.h/.cpp          # 揉洗（重复正反转）
                ├── spin_action.h/.cpp          # 脱水
                └── wash_program_action.h/.cpp  # 程序组装与剩余时间
```

## 2. 构建

### 2.1 依赖

- 已构建安装的 cpp-tbox，默认 `$HOME/.tbox`（头文件 `$HOME/.tbox/include`，库 `$HOME/.tbox/lib`）；
- C++17 编译器（`g++`）；
- 链接库：`tbox_main/coroutine/terminal/network/websocket/http/crypto/flow/eventx/event/log/trace/util/base`，以及 `z`、`pthread`、`dl`。

### 2.2 编译

```bash
cd src
make            # 生成 src/washing_machine
make clean      # 清理 .o/.d
make distclean  # 清理可执行文件与 libwm.a
```

`src/Makefile`：

- `OBJECTS = apps.o build_time.o`；
- 先构建 `wm/libwm.a`，再链接生成 `washing_machine`；
- `build_time.cpp` 每次 make 强制重编译，保证构建时间最新。

`src/wm/Makefile`：

- **显式列出**所有目标文件（`OBJECTS = ...`），新增 `.cpp` 必须在此追加对应 `.o`；
- `CXXFLAGS := -std=c++17 -I. -I$(HOME)/.tbox/include/ -fPIC -MMD -MP -DMODULE_ID='"wash"'`；
- `-MMD -MP` 生成头文件依赖 `.d`，自动跟踪头文件变化。

### 2.3 运行

```bash
# 工程根目录
./run.sh
# 或
./src/washing_machine -c ./config/default.conf
```

必须在工程根目录运行，`res/audio/*.wav` 使用相对路径。

## 3. 新增模块/文件的步骤

1. 在 `src/wm/<module>/` 下创建 `.h/.cpp`；
2. 把新的 `.o` 加入 `src/wm/Makefile` 的 `OBJECTS`；
3. 若为新模块：
   - 实现 `SubModule`（构造时传入 `AppContext&`）；
   - 在 `App` 构造函数中按依赖顺序 `add()`；
   - 如需对外提供接口，在 `app_context.h` 增加 getter 并在 `App` 中实现；
4. 在 `App::onInit/onStart/onStop` 或模块自身生命周期中初始化/清理资源；
5. 所有新文件添加 MIT 许可头（参考 `LICENSE`）。

## 4. 线程与资源

| 资源 | 线程 |
|------|------|
| 状态机、动作、定时器、HTTP/WS 回调 | 事件循环线程 |
| recorder 写文件 | `WorkThread` |
| settings 落盘 | tbox 线程池 |
| 仿真时钟 | 事件循环线程（TimerEvent） |

- 动作/模块析构时必须停止并删除自己创建的 `TimerEvent`、`WsServer`；
- 组合动作（`SequenceAction`/`RepeatAction`）负责删除子动作；
- HTTP 服务器由 `HttpServiceImpl` 统一停止/删除，页面中间件无需处理。

## 5. 文档与许可

- 文档：`docs/`，索引见 [docs/README.md](README.md)；
- 许可：MIT，见 `LICENSE`；
- 所有源代码/构建脚本均带有许可头。