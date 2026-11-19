# 总体架构

## 1. 设计目标

本程序是一个**行为仿真器**：不驱动真实硬件，而是用软件模拟洗衣机的外设、面板、物理过程与工作流程。

架构要点：

- 基于 `tbox::main::Module` 的模块树，采用 `App + AppContext + SubModule + Parent` 的父子模块委派模式；
- 子模块只通过各自的 `Parent` 接口向上汇报，不直接依赖 `App` 实现；
- 顶层主状态机使用 cpp-tbox `modules/flow` 的 `StateMachine`；
- 事件总线使用 `tbox::flow::EventPublisherImpl`；
- 工作流程由 `tbox::flow` 动作树组装，动作基类派生自 `tbox::flow::EventAction`；
- 动作通过 `BrainContext` 访问 brain 内部资源；
- `src/apps.cpp` 注册 App，子模块编译为 `libwm.a`，`config/default.conf` 作为配置文件，Makefile 构建。

## 2. 进程入口与模块树

`src/apps.cpp` 实现 tbox main 的注册入口：

```cpp
void RegisterApps(tbox::main::Module &apps, tbox::main::Context &ctx) {
  apps.add(hevake::washing_machine::Create(ctx));
}
```

`Create()` 创建 `App`。`App` 本身是名为 `wash` 的模块，构造时按固定顺序挂载七个子模块：

```text
wash (App)
├── config      ConfigImpl
├── recorder    RecorderImpl
├── database    DatabaseImpl
│   └── settings  SettingsImpl
├── http        HttpServiceImpl
├── hmi         HmiImpl
├── spine       SpineImpl
└── brain       BrainImpl
```

顺序很重要：

- `config` 最先初始化，后续模块在 `onInit` 中即可读取 `AppContext::config()`；
- `http` 必须早于 `hmi` / `spine`：它们的 `onStart` 需要向 HTTP 服务注册页面与 WebSocket；
- `brain` 最后初始化/启动，此时其他模块已就绪。

## 3. 生命周期

tbox main 的 `Module` 生命周期与本程序的实现：

| 阶段 | 调用顺序 | 本程序主要动作 |
|------|----------|----------------|
| 填默认配置 | 父 → 子 | config/recorder/database/settings 提供默认配置项 |
| initialize | `App::onInit` → 子模块按 add 顺序 `onInit` | 创建定时器、注册终端命令、HTTP 绑定端口、加载个性化设置 |
| start | `App::onStart` → 子模块按 add 顺序 `onStart` | 启动定时器、启动状态机、订阅事件、启动 HTTP 监听、注册页面/WS |
| stop | 子模块按 add 逆序 `onStop` → `App::onStop` | brain 停止动作与状态机 → spine/hmi 停止 WebSocket → http 停止监听 |
| cleanup | 子模块按 add 逆序 `onCleanup` → `App::onCleanup`，再析构 | recorder 清理线程池、http 释放服务器、settings 等资源回收 |

> 因为父模块 `onInit/onStart` 先于子模块执行，`App` 可以在子模块启动前完成全局准备；停止时反向顺序保证“使用者先停、被使用者后停”。

## 4. AppContext：依赖注入

`AppContext` 是各子模块访问其他模块与公共资源的唯一入口，由 `App` 实现：

```cpp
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

  virtual void occurFault(FaultCode code) = 0;
  virtual void solveFault(FaultCode code) = 0;
};
```

- 子模块基类 `SubModule` 持有 `AppContext&`，因此各模块可直接写 `app_ctx_.spine()`、`app_ctx_.config()` 等；
- 动作不直接使用 `AppContext`，而是使用 brain 内部的 `BrainContext`（见 [brain](modules/brain.md)），它提供相同的访问能力外加事件发布接口；
- 故障集合由 `App` 统一维护，`occurFault/solveFault` 去重并通知 HMI。

## 5. Parent 接口：自下而上的汇报

模块间“下级向上级汇报”通过各自的 `Parent` 接口完成，避免直接持有对方实现：

```text
Hmi::Parent  ← App
  on_Hmi_startPausePressed()
  on_Hmi_stopPressed()
  on_Hmi_powerPressed()
  on_Hmi_userActivity()
  on_Hmi_lidStatusChanged(bool)

Spine::Parent ← App
  on_Spine_waterLevelChanged(int)
  on_Spine_drumRotationChanged(bool)

Brain::Parent ← App
  on_Brain_workStateChanged(WorkState)
  on_Brain_remainingTimeChanged(uint32_t)
  on_Brain_currentActionChanged(std::string)
  on_Brain_powerModeChanged(PowerMode)
  on_Brain_workFinished(WashMode)
```

`App` 只做转发：

- HMI 按钮/机盖 → `App` → `Brain`；
- Spine 水位/滚筒传感器 → `App` → `Brain`；
- Brain 工作状态/剩余时间/当前动作/完成事件 → `App` → `HMI`（显示与蜂鸣器）。

## 6. 典型数据流

### 6.1 用户按键

```text
浏览器 / 终端命令
        │
        ▼
HmiImpl（面板可用性、运行状态检查）
        │  Hmi::Parent
        ▼
App
        │
        ▼
BrainImpl::onStartPausePressed() / onStopPressed() / onPowerPressed()
        │  publishEvent(EventId)
        ├──▶ main_sm_.run(event)          主状态机
        └──▶ event_publisher_.publish()   动作订阅者
```

### 6.2 传感器变化（水位/滚筒）

```text
SpineImpl（仿真实钟推进，水位/电机状态变化）
        │  Spine::Parent
        ▼
App
        │
        ▼
BrainImpl::onWaterLevelChanged() / onDrumRotationChanged()
        │  publishEvent()
        │
        ├──▶ main_sm_（传感器事件不驱动主状态机，避免递归）
        └──▶ event_publisher_
                 │
                 ├──▶ FillAction / DrainAction（水位判断）
                 └──▶ MotorAction（滚筒/机盖异常判断）
```

### 6.3 动作故障

```text
步骤 Action block(Reason(故障码))
        │ 逐级向上
        ▼
WashProgram（SequenceAction 阻塞回调）
        │
        ▼
BrainImpl::onWorkActionBlocked()
        ├── raiseFault(code) → Spine 收尾 + AppContext::occurFault()
        └── publishEvent(kWorkBlocked) → 主状态机 Working → Paused
```

### 6.4 动作结束

```text
WashProgram finish()
        │
        ▼
BrainImpl::onWorkActionFinished()
        └── publishEvent(kWorkFinished / kWorkFailed)
                └── 主状态机 → Idle；成功时 Parent 通知 HMI 播放完成音
```

### 6.5 状态上报

```text
BrainImpl 定时器（每 sim_tick_ms）
        ├── reportRemainingTime()  → Parent → App → HMI
        └── reportCurrentAction()  → Parent → App → HMI

Spine/HMI 状态变化 → 各自的 WebSocket 客户端推送
```

## 7. 线程模型

- 所有模块、状态机、动作、定时器均运行在 tbox 事件循环线程上，彼此直接调用无需加锁；
- `recorder` 使用独立 `WorkThread` 异步写操作记录；
- `database.settings` 使用线程池异步落盘；
- HTTP/WebSocket 回调也由事件循环线程执行，因此可直接访问 `HmiImpl` / `SpineImpl` 的成员。

## 8. 模块文档索引

| 模块 | 文档 |
|------|------|
| config | [modules/config.md](modules/config.md) |
| http | [modules/http.md](modules/http.md) |
| hmi | [modules/hmi.md](modules/hmi.md) |
| spine | [modules/spine.md](modules/spine.md) |
| brain | [modules/brain.md](modules/brain.md) |
| database | [modules/database.md](modules/database.md) |
| recorder | [modules/recorder.md](modules/recorder.md) |