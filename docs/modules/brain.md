# brain 模块

源码目录：`src/wm/brain/`

```text
brain.h                        Brain 抽象接口 + Parent 上报接口
brain_context.h                BrainContext：动作访问模块与事件总线的接口
brain_impl.h/.cpp              BrainImpl：装配、工作控制、故障、电源、定时上报
brain_impl_event.cpp           外部事件回调（传感器/按键/机盖）
brain_impl_sm.cpp              主状态机初始化、路由、guard 与事件处理
brain_impl_shell.cpp           dump / graphviz 终端命令
sm_funcs.h                     状态机判定/动作/事件处理类型定义
event_id.h/.cpp                MainState / EventId 与字符串转换
event_action.h/.cpp            EventAction：日志、记录、事件订阅
actions/                       洗衣步骤动作与组合动作
```

Brain 是程序的“决策中心”：接收 HMI 的用户操作与 Spine 的传感器事实，驱动主状态机与动作树，处理故障与电源，并向 App/HMI 上报运行状态。

## 1. 对外接口

### 1.1 `Brain`（提供给其他模块）

```cpp
void onStartPausePressed();
void onStopPressed();
void onPowerPressed();
void onUserActivity();
void onLidStatusChanged(bool is_open);
WorkState workState() const;

// 传感器上报（由 Spine 调用）
void onWaterLevelChanged(int level);
void onDrumRotationChanged(bool is_rotating);
```

### 1.2 `Brain::Parent`（向 App 上报）

```cpp
on_Brain_workStateChanged(WorkState);
on_Brain_remainingTimeChanged(uint32_t);
on_Brain_currentActionChanged(const std::string&);
on_Brain_powerModeChanged(PowerMode);
on_Brain_workFinished(WashMode);
```

### 1.3 `BrainContext`（给动作使用）

`BrainImpl` 同时实现 `BrainContext`，动作只依赖它：

```cpp
tbox_ctx() / app_ctx() / recorder() / spine() / hmi() / config()
publishEvent(EventId, const void *extra = nullptr)
event_publisher()
```

- 动作通过 `brain_ctx_.config()` 直接读取参数；通过 `spine()/hmi()` 操作外设与读取机盖；
- `EventAction` 构造时用 `brain_ctx.event_publisher()` 接入事件总线；
- 外部模块拿不到发布器，事件总线完全属于 Brain。

## 2. 主要成员

| 成员 | 作用 |
|------|------|
| `main_sm_` | 主状态机（`tbox::flow::StateMachine`） |
| `event_publisher_` | `tbox::flow::EventPublisherImpl`，向动作与 Brain 自身广播事件 |
| `tick_timer_` | 每 `spine.tickMs()` 触发，刷新剩余时间/当前动作 |
| `idle_sleep_timer_` | 空闲自动休眠定时器（一次性） |
| `work_action_` | 当前 `WashProgramAction`，同一时刻最多一个 |
| `power_mode_` | 当前电源模式 |
| `active_fault_` | 当前活动故障（同一时刻只记录一个） |
| `fault_water_level_` | 发生进/排水故障时的水位，用于判断自动消除 |
| `is_lid_open_` | 最新的机盖状态 |
| `last_mode_` | 上一次启动的洗衣模式 |
| `last_work_succ_` | 上一次工作结果 |
| `last_reported_minutes_` / `last_reported_action_` | 上报去重 |

## 3. 主状态机

### 3.1 状态

定义在 `event_id.h`：

| State | 含义 |
|-------|------|
| `kIdle` | 空闲中 |
| `kWorking` | 工作中 |
| `kPaused` | 暂停中（用户暂停或故障阻塞） |
| `kSleeping` | 休眠中 |

初始状态是 `kSleeping`（上电默认休眠）。`main_sm_` 在 `BrainImpl::onStart()` 中 `start()`。

### 3.2 路由

| From | Event | To | Guard | Action |
|------|-------|----|-------|--------|
| Idle | `kStartPressed` | Working | — | `startWork()` |
| Idle | `kSleepRequested` | Sleeping | — | —（进入状态触发 `enterSleep`） |
| Sleeping | `kPowerPressed` | Idle | — | `wakeUp()` |
| Working | `kPausePressed` | Paused | — | `pauseWork()` |
| Working | `kStopPressed` | Idle | — | `stopWork()` |
| Working | `kWorkBlocked` | Paused | — | 记录日志 |
| Working | `kWorkFinished` | Idle | — | 成功时通知 Parent 播放完成音 |
| Working | `kWorkFailed` | Idle | — | 记录日志 |
| Paused | `kResumePressed` | Working | `is_can_resume` | `resumeWork()` |
| Paused | `kStopPressed` | Idle | — | `stopWork()` |

`is_can_resume`：当前故障为 `kNone` 或 `kMotorFault` 时允许继续；其他故障（01/02/03）未消除时拒绝并写日志/recorder。

### 3.3 状态内事件处理

| State | Event | Handler |
|-------|-------|---------|
| Working | `kLidStatusChanged` | 机盖打开且电机正在转 → `forcePause()` + `raiseFault(kLidOpen)`，返回 Paused；否则忽略 |
| Paused | `kLidStatusChanged` | 机盖合上且当前故障是 `kLidOpen` → 自动清除，保持 Paused |

状态切换回调统一调用 `onMainStateChanged()`：刷新工作状态、剩余时间、当前动作。

### 3.4 状态切换副作用

- 进入 Idle：`enterIdle()` → 启动空闲休眠定时器；
- 离开 Idle：`exitIdle()` → 停止空闲休眠定时器；
- 进入 Sleeping：`enterSleep()` → `spine.setPowerMode(Sleep)`，通知 Parent；
- 离开 Sleeping：`wakeUp()` → `spine.setPowerMode(Work)`，通知 Parent。

## 4. 事件系统

### 4.1 EventId

| EventId | 含义 | extra |
|---------|------|-------|
| `kStartPressed` | 开始 | — |
| `kPausePressed` | 暂停 | — |
| `kResumePressed` | 继续 | — |
| `kStopPressed` | 停止 | — |
| `kWorkFinished` | 工作正常结束 | — |
| `kWorkFailed` | 工作失败结束 | — |
| `kWorkBlocked` | 工作因故障阻塞 | — |
| `kSleepRequested` | 请求休眠 | — |
| `kPowerPressed` | 电源键唤醒 | — |
| `kLidStatusChanged` | 机盖状态变化 | `const bool*` |
| `kWaterLevelChanged` | 水位变化 | `const int*` |
| `kDrumRotationChanged` | 滚筒旋转状态变化 | `const bool*` |

`kAny` 仅作为状态机的“任意事件”占位，不实际发布。

### 4.2 publishEvent

```cpp
void BrainImpl::publishEvent(EventId event_id, const void *extra_data)
{
  const TboxEvent event(event_id, extra_data);

  // 传感器事件不驱动主状态机，避免动作启动时的同步传感器事件造成递归
  if (event_id != kWaterLevelChanged && event_id != kDrumRotationChanged)
    main_sm_.run(event);

  event_publisher_.publish(event);
}
```

- 用户操作/工作结果类事件：先驱动状态机，再广播给动作；
- 传感器类事件：只广播，不进入状态机（状态机没有对应路由，进入也无意义且可能递归）。

### 4.3 发布器的订阅语义

`tbox::flow::EventPublisherImpl::publish()` 的行为：

1. 复制当前订阅者列表；
2. **从后往前**调用 `onEvent()`；
3. 某个订阅者返回 `true` 表示“消费事件”，停止继续分发；返回 `false` 则继续向前一个订阅者。

本程序中的订阅者：

- `BrainImpl`：在 `onStart()` 最早的时机订阅，`onEvent()` 只处理水位/机盖的故障自动消除，永远返回 `false`；
- `EventAction`：在动作 `onStart()/onResume()` 时订阅，`onPause/onStop/onBlock/onFinish` 时退订。

由于动作后订阅、位于列表末尾，所以动作先收到事件；若动作消费（返回 true），Brain 收不到。这不影响故障自动消除：该逻辑只在 `kPaused` 下生效，而暂停时动作已经退订。

### 4.4 Brain 的事件订阅

```cpp
bool BrainImpl::onEvent(tbox::flow::Event event)
{
  if (event.id == kWaterLevelChanged || event.id == kLidStatusChanged)
    checkFaultAutoClear();
  return false;  // 广播事件，继续允许其他订阅者处理
}
```

## 5. EventAction 与 StepAction

### 5.1 EventAction

所有 brain 动作派生自 `hevake::washing_machine::EventAction`，它又派生自 `tbox::flow::EventAction`：

- 构造：`tbox::flow::EventAction(loop, type, brain_ctx.event_publisher())`；
- 运行期自动订阅事件，暂停/停止/阻塞/结束时自动退订；
- 默认 `onEvent()` 返回 `false`，派生类按需重写；
- 在每个生命周期节点统一写日志与 `recorder`（开始/停止/暂停/恢复/阻塞/成功/失败/超时）；
- 提供受保护的 `publishEvent()` 便捷方法。

### 5.2 StepAction

`StepAction` 是所有“有固定时长步骤”的基类：

- 构造时创建自己的 `duration_timer_`（一次性 `tbox::event::TimerEvent`）；
- `onStart()`：设置剩余时长，调用 `startDevices()`，再启动时长定时器（若 `planned_secs > 0`）；
- 使用 `simMsToRealMs()` 将仿真毫秒换算为真实定时器毫秒（`ceil(sim_ms / time_scale)`）；
- `end_sim_ms_` 记录预计结束的仿真时刻，`remainingSecs()` 在运行中动态计算剩余；
- 暂停/停止/阻塞时 `captureRemaining()` 保存剩余仿真时长，停止设备；
- 恢复时重新 `startDevices()` 并按剩余时长重启定时器；
- 时长定时器到期 `onDurationTimeout()`：`finish(true)`（Fill/Drain 不使用时长定时器，而是自己的防堵定时器）；
- `onBlock()` 会重置时长定时器，避免阻塞期间超时；
- 派生类只需实现 `startDevices()` / `stopDevices()`，需要异常检测时重写 `onEvent()` 或使用自己的定时器。

## 6. 动作详解

动作树顶层是 `WashProgramAction`，内部由 `SequenceAction` 组合步骤；步骤内部可能再嵌套 `RepeatAction` / `SequenceAction` / `MotorAction`。

### 6.1 FillAction — 进水

- 目标：水位达到 `target_level`；
- `startDevices()`：关闭排水阀、打开进水阀；若当前水位已达标直接 `finish(true)`；否则启动防堵定时器；
- `onEvent(kWaterLevelChanged)`：
  - 水位达到目标 → `finish(true)`；
  - 水位上升 → 重置防堵定时器；
- 防堵定时器到期（`inlet_timeout_secs`）：水位没有上升 → `block(kInletBlocked)`；
- `stopDevices()`：关闭进水阀。

### 6.2 DrainAction — 排水

与 Fill 对称：

- 目标：水位降到 0；
- `startDevices()`：关进水阀、开排水阀；
- `onEvent(kWaterLevelChanged)`：降到 0 → 成功；水位下降 → 重置防堵定时器；
- 超时 → `block(kDrainBlocked)`；
- `stopDevices()`：关闭排水阀。

### 6.3 MotorAction — 电机

参数：速度（Slow/Fast）、方向（Forward/Reverse）、时长（仿真秒）。

- `startDevices()`：
  - 机盖打开 → 立即 `block(kLidOpen)`；
  - 启动电机；
  - 启动一次性检查定时器（`motor_check_secs`）；
- 检查定时器到期：滚筒未转动 → `block(kMotorFault)`；
- `onEvent`：
  - `kLidStatusChanged` 且打开、动作运行中 → `block(kLidOpen)`；
  - `kDrumRotationChanged` 且变成“不转”、动作运行中 → `block(kMotorFault)`；
- `stopDevices()`：停止检查定时器 + 停止电机；
- 时长由 `StepAction` 管理，到期成功结束。

### 6.4 WashAction — 揉洗

- 内部结构：

```text
WashAction (StepAction, duration)
└── RepeatAction (Mode::kBreakFail)
    └── SequenceAction
        ├── MotorAction Slow Forward  (wash_reverse_secs)
        └── MotorAction Slow Reverse  (wash_reverse_secs)
```

- 启动时重置并启动重复序列，持续到 WashAction 自身时长到期；
- 停止/暂停时 `forceStop()` 内部序列，电机立即停止；
- 任一 MotorAction 阻塞会通过回调向上传递为 WashAction 阻塞。

### 6.5 SpinAction — 脱水

- 内部结构：

```text
SpinAction (StepAction, duration)
└── MotorAction Fast Forward (duration)
```

- 启动时关闭进水阀、打开排水阀（排残余水）、启动快速正转；
- 停止时停止电机并关闭排水阀。

### 6.6 SoakAction — 浸泡

- 自身时长 `duration_sec`（正常洗为 600 仿真秒）；
- 搅动序列：

```text
SequenceAction
├── MotorAction Slow Forward  (soak_stir_duration_secs)
└── MotorAction Slow Reverse  (soak_stir_duration_secs)
```

- 开始/恢复时立即执行一次搅动；
- `kPersist` 定时器每 `soak_stir_interval_secs` 触发一次搅动；
- 暂停/停止时关闭定时器并 `forceStop()` 搅动序列；
- 若上一次搅动尚未结束，本次触发跳过。

### 6.7 WashProgramAction — 洗衣程序

- 构造时按模式创建步骤并加入 `SequenceAction(kAnyFail)`；
- 子动作完成回调 → `finish()`；子动作阻塞回调 → `block()`；
- 记住当前步骤索引 `current_index_`（通过每个步骤的 `on_started` 更新）；
- `remainingSecs()` = 当前步骤剩余 + 后续步骤的计划时长；
- `currentActionName()` 返回当前步骤的 `actionName()`；
- `onStart/onForcePause/onRequestPause/onResume/onForceStop/onRequestStop/onReset` 全部向内部序列传播。

## 7. 洗衣程序构成

定义在 `WashProgramAction::build*Program()`：

### 正常洗 Normal

```text
进水 → 浸泡10分（开始及每分钟搅动3秒）→ 揉洗10分 → 排水
→ 进水 → 揉洗5分 → 排水 → 脱水5分
→ 进水 → 揉洗5分 → 排水 → 脱水10分
```

### 快洗 Quick

```text
进水 → 揉洗5分 → 排水 → 脱水2分
→ 进水 → 揉洗2分 → 排水 → 脱水5分
```

### 脱水 Spin

```text
排水 → 脱水10分
```

所有时长均为仿真秒。

## 8. 工作控制

### 8.1 开始 `startWork()`

1. 停止并删除上一个 `work_action_`；
2. 清空故障与上报缓存；
3. 读取 HMI 当前模式与水位；
4. 创建 `WashProgramAction(*this, mode, water_level)`；
5. 注册完成/阻塞回调；
6. 调用 `start()`；失败则 `runNext(publishEvent(kWorkFailed))`。

### 8.2 暂停/继续/停止

- `pauseWork()`：`work_action_->forcePause()`，记录并刷新剩余时间；
- `resumeWork()`：若当前故障是 `kMotorFault`，先清除并 `AppContext::solveFault()`；然后 `work_action_->resume()`；
- `stopWork()`：`forceStop()`，清除当前故障，清空当前动作缓存。

### 8.3 完成与阻塞

- `onWorkActionFinished()`：写 recorder；发布 `kWorkFinished` 或 `kWorkFailed`；
- `onWorkActionBlocked()`：校验故障码范围 → `raiseFault(code)` → 发布 `kWorkBlocked`（Working → Paused）。

## 9. 故障处理

故障码定义：

| 码 | 枚举 | 触发 | 消除 |
|----|------|------|------|
| 01 | `kLidOpen` | 电机启动时或运行中开盖 | 合盖后自动消除，保持暂停 |
| 02 | `kInletBlocked` | 进水超时（水位不上升） | 水位上升后自动消除，保持暂停 |
| 03 | `kDrainBlocked` | 排水超时（水位不下降） | 水位下降后自动消除，保持暂停 |
| 04 | `kMotorFault` | 电机启动后滚筒不转、或运行中停转 | 按继续键清除并继续 |

`raiseFault(code)`：

1. 若已有活动故障则忽略（同一时刻只保留一个）；
2. 记录 `active_fault_`；
3. 停止电机；记录 `fault_water_level_`；
4. 02/03 时保持对应阀门打开等待水位变化；其他故障关闭两阀；
5. 写日志并 `AppContext::occurFault()`（App 维护故障集合 → HMI 显示/蜂鸣器）。

`checkFaultAutoClear()`：

- 仅在 `kPaused` 且存在活动故障时执行；
- 01：机盖已合上 → 清除；
- 02：当前水位 > 故障时水位 → 清除；
- 03：当前水位 < 故障时水位 → 清除；
- 04：不自动清除；
- 清除后关闭两阀、`AppContext::solveFault()`、刷新剩余时间，机器保持暂停等待用户按继续。

此外主状态机的 `on_lid_changed_working` 处理器也在电机运行时收到开盖时执行 `forcePause + raiseFault`；`on_lid_changed_paused` 在合盖时清除 01，二者与上面的事件订阅逻辑互为补充。

## 10. 电源模式与空闲休眠

- 上电/进入 Sleep：`SpineImpl::setPowerMode(Sleep)` 停止仿真时钟、关闭阀门、停止电机；
- 唤醒：`setPowerMode(Work)`；
- 空闲休眠定时器：
  - `enterIdle()` 启动一次性定时器；
  - 实际等待 = `idle_sleep_secs * 1000 / sim_time_scale` 毫秒；
  - 到期且仍在 Idle → 发布 `kSleepRequested`；
  - 用户活动（面板操作）会重置计时（`on_Hmi_userActivity` → `startIdleSleepTimer`）；
- 电源键：
  - Idle → `kSleepRequested`；
  - Sleeping → `kPowerPressed`；
  - Working/Paused → 忽略并记录。

## 11. 定时上报

- `tick_timer_` 每 `spine.tickMs()` 真实毫秒触发 `onTick()`；
- `reportRemainingTime()`：剩余秒数向上取整为分钟，与上次相同则跳过；变化时调用 Parent；
- `reportCurrentAction()`：取 `work_action_->currentActionName()`，空闲时为空；变化时调用 Parent；
- 状态切换时也会立即刷新这三个值（`onMainStateChanged`）。

## 12. 诊断

| 命令 | 说明 |
|------|------|
| `/wash/brain/dump` | JSON：主状态、工作状态、电源模式、故障码、剩余时间、机盖、故障水位、上次模式/结果、上报缓存、当前动作树 |
| `/wash/brain/graphviz_sm` | 主状态机 Graphviz DOT |
| `/wash/brain/graphviz_work` | 当前洗衣程序 Action 树 DOT |

日志前缀 `[BRAIN]`，recorder 中记录主状态机变化、故障发生/消除、用户暂停/继续/停止等。