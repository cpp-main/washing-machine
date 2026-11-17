# hmi 模块

源码：`src/wm/hmi/hmi.h`、`hmi_impl.h/.cpp`、`hmi_impl_shell.cpp`、`web_page.h/.cpp`

## 1. 职责

HMI 负责人机交互的“软件面板”：

- 维护用户选择：水位档位、洗衣模式、机盖状态；
- 接收按钮、机盖、终端命令与网页 WebSocket 命令；
- 把用户操作通过 `Hmi::Parent` 上报给 `App`，由 `App` 转给 `Brain`；
- 接收 `Brain` 经 `App` 转发的状态，更新数码显示、指示灯、网页状态、蜂鸣器；
- 提供 HMI 页面 `/hmi`（页面与 WebSocket 注册到 App 的 HTTP 服务）；
- 读写个性化设置（通过 `database.settings`）。

HMI **不决定**洗衣流程，也不直接操作电机/阀门；它只负责“面板”和“传感器（机盖）”。

## 2. 对外接口

### 2.1 提供的读取接口

```cpp
virtual int waterLevel() const;      // 1~5
virtual WashMode washMode() const;   // Normal / Quick / Spin
virtual bool isLidOpen() const;      // 机盖传感器
```

`BrainImpl::startWork()` 在启动洗衣程序时读取 `washMode()` 与 `waterLevel()` 作为本次程序参数。

### 2.2 接收 Brain 上报

```cpp
onWorkStateChanged(WorkState)          // 空闲/工作/暂停
onRemainingTimeChanged(uint32_t)       // 剩余秒数
onCurrentActionChanged(std::string)    // Fill/Drain/Soak/Wash/Spin
onFaultChanged(FaultCode)              // 故障码
onPowerModeChanged(PowerMode)          // 工作/休眠
onWorkFinished()                       // 程序完成 → 播放完成音
```

这些接口由 `App` 转发调用。HMI 更新内部字段后：

- 重新渲染 LED/数码显示；
- 通过 `/hmi/ws` 向所有网页客户端广播 `state`。

### 2.3 向 App 上报（`Hmi::Parent`）

```cpp
on_Hmi_startPausePressed()
on_Hmi_stopPressed()
on_Hmi_powerPressed()
on_Hmi_userActivity()
on_Hmi_lidStatusChanged(bool)
```

`App` 收到后转给 `BrainImpl`。注意 `on_Hmi_userActivity()` 不改变状态机，只用于复位空闲休眠计时。

## 3. 内部状态

| 字段 | 含义 |
|------|------|
| `water_level_` | 用户选择的水位 1~5，默认 1 |
| `mode_` | 洗衣模式，默认 Normal |
| `is_lid_open_` | 机盖状态（HMI 是机盖传感器的拥有者） |
| `work_state_` | 最近一次 Brain 上报的工作状态 |
| `remaining_secs_` | 最近一次剩余时间 |
| `fault_code_` | 当前故障码 |
| `power_mode_` | 工作/休眠 |
| `current_action_` | 当前步骤名称 |
| `last_display_line_` | 数码/日志去重 |
| `audio_done_file_` / `audio_fault_file_` | 提示音文件路径 |
| `ws_server_` / `ws_clients_` | HMI WebSocket 服务与连接集合 |

## 4. 生命周期

| 阶段 | 行为 |
|------|------|
| `onInit` | 读取音频路径并检查文件存在；注册终端命令 |
| `onStart` | 渲染初始 LED/显示；`startWeb()` 注册 `/hmi`、`/audio/*` 并启动 `/hmi/ws` |
| `onStop` | `stopWeb()` 停止 WebSocket、清空客户端集合 |
| 析构 | 再次 `stopWeb()` 兜底 |

`startWeb()` 先检查 `app_ctx_.http().isRunning()`。HTTP 未启用时仅打印警告，HMI 其余功能（终端命令、液晶、蜂鸣器逻辑）仍可工作。

## 5. 按钮与操作约束

### 5.1 面板可用性

`checkPanelAvailable(action)`：

- `power_mode_ == kWork` 时返回 true，并调用 `parent_.on_Hmi_userActivity()`（空闲时会重置休眠计时）；
- 休眠时打印警告、写 recorder，并通过 WebSocket 发送 `notice`，返回 false。

电源键是例外：休眠时也允许按下（用于唤醒）。

### 5.2 各按钮行为

| 操作 | 约束 | 行为 |
|------|------|------|
| 水位 | 必须面板可用；必须空闲 | `water_level_ = water_level_ % 5 + 1`，更新 LED，广播 |
| 模式 | 必须面板可用；必须空闲 | Normal → Quick → Spin → Normal，更新 LED，广播 |
| 开始/暂停 | 必须面板可用 | 上报 `on_Hmi_startPausePressed()`，由 Brain 根据主状态决定 Start/Pause/Resume |
| 停止 | 必须面板可用 | 上报 `on_Hmi_stopPressed()` |
| 电源 | 始终可用 | 上报 `on_Hmi_powerPressed()` |
| 机盖 | 必须面板可用 | 翻转/设置 `is_lid_open_`，上报 `on_Hmi_lidStatusChanged()`，广播 |
| 保存个性化 | 必须面板可用 | 把当前水位/模式写入 `database.settings` |
| 使用个性化 | 必须面板可用且空闲 | 从 settings 读取并应用水位/模式 |

运行中尝试改水位/模式会被拒绝并广播一次状态，让网页回弹到当前值。

机盖本身不是“故障”的直接来源：Brain 在主状态机中判断“电机是否运行”，只有电机运行时开盖才进入 01 故障。

## 6. 显示与蜂鸣器

### 6.1 LED 与数码显示

- 休眠：所有 LED/数码显示关闭（日志中显示 `off (sleep)`）；
- 水位 LED：1~5 档，当前档位为 `●`；
- 模式 LED：Normal/Quick/Spin，当前模式为 `●`；
- 数码显示优先级：
  1. 休眠 → `Sleep`
  2. 有故障 → 两位故障码（如 `01`）
  3. 工作/暂停 → 剩余分钟（向上取整）
  4. 空闲 → `Idle`
- 网页 `buildStateJson()` 提供更完整的展示字段（显示文本、故障文本、状态标签等）。

### 6.2 蜂鸣器

- 程序完成：`onWorkFinished()` → `playBuzzer("done")`；
- 故障发生：`onFaultChanged(code != kNone)` → `playBuzzer("fault")`；
- 实际音频由浏览器播放：HMI 通过 WebSocket 发送 `{"type":"buzzer","kind":"done|fault","audio":"/audio/..."}`；
- 音频文件由 HMI 自己的 HTTP 中间件提供：`/audio/done.wav`、`/audio/fault.wav`（`res/audio/` 下文件，可用 `tools/gen_audio.py` 重新生成）。

浏览器通常要求先与页面交互一次才允许自动播放；点击过任意按钮后即可正常出声。

## 7. 个性化设置

- 写入：`savePersonalization()` → `settings.saveWashPreference({water_level, mode})`；
- 读取：`usePersonalization()` → `settings.getWashPreference()`，仅在空闲状态可用；
- 持久化、防抖与异步落盘由 `database.settings` 负责（见 [database](database.md)）；
- 网页状态中包含 `has_personalization`、`saved_water_level`、`saved_mode`，用于显示“已保存：N 档 / 模式”。

## 8. WebSocket（`/hmi/ws`）

Server → 浏览器：

| 消息 | 说明 |
|------|------|
| `{"type":"state", ...}` | 连接建立时发送一次；状态变化时广播 |
| `{"type":"buzzer","kind":"done|fault","audio":"..."}` | 播放提示音 |
| `{"type":"notice","text":"..."}` | 面板不可用等提示 |

浏览器 → Server：

| 命令 | 等价按钮 |
|------|----------|
| `press_start_pause` | 开始/暂停/继续 |
| `press_stop` | 停止 |
| `press_power` | 电源 |
| `press_water_level` | 水位 |
| `press_mode` | 模式 |
| `toggle_lid` | 机盖开/合 |
| `save_personalization` | 保存个性化 |
| `use_personalization` | 使用个性化 |
| `get_state` | 请求一次当前状态 |

连接管理：`onWsConnected` 记录 token 并立即推送状态；`onWsDisconnected` 移除；`broadcastState()` 复制客户端集合后逐个发送。

详细字段见 [web-api.md](../web-api.md)。

## 9. 网页

`web_page.cpp` 内嵌一页 HTML/CSS/JS（`kHmiWebPage`），由 `/hmi` 返回：

- 数码显示、剩余时间、状态、当前动作、机盖、电源模式；
- 水位/模式 LED 与按钮；
- 开始/暂停/继续、停止、电源；
- 个性化设置；
- 蜂鸣器动画与音频播放；
- 机盖模拟按钮；
- 顶部提供“← 主页”和“外设面板”链接；
- 休眠时“唤醒”按钮带橙色脉冲高亮（`.power-btn.attention`）；
- WebSocket 断线 1.2 秒自动重连。

## 10. 终端命令

见 [terminal-commands.md](../terminal-commands.md#hmi)。主要命令：`press_water_level`、`press_mode`、`press_start_pause`、`press_stop`、`press_power`、`save_personalization`、`use_personalization`、`lid_open <bool>`、`dump`。

## 11. 诊断

- `/wash/hmi/dump`：水位、模式、机盖、工作状态、剩余时间、故障码、电源模式、当前动作、网页启用/客户端数、音频路径等。
- 日志前缀：`[HMI]`、`[HMI][BUTTON]`、`[HMI][LED]`、`[HMI][DISPLAY]`、`[HMI][WEB]`、`[HMI][BUZZER]`、`[HMI][SENSOR]`。