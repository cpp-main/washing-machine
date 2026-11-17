# Web 接口

HTTP 服务由 App 的 `http` 模块统一提供，监听地址由 `wash.config.http_bind` 配置（默认 `0.0.0.0:18080`）。

## 1. 页面

| 路径 | 页面 |
|------|------|
| `/` | 主页，跳转 HMI 与外设页面 |
| `/hmi` | 人机交互面板 |
| `/spine` | 外设（执行机构与传感器）页面 |
| `/audio/done.wav` | 完成提示音（HMI 注册） |
| `/audio/fault.wav` | 故障提示音（HMI 注册） |
| `/favicon.ico` | 204 |

`http_bind` 为空字符串时，以上页面全部不可用，程序仅保留终端操作。

## 2. HMI WebSocket：`/hmi/ws`

### 2.1 Server → 浏览器

#### `state`

连接建立时发送一次；HMI 状态变化时广播。

| 字段 | 类型 | 说明 |
|------|------|------|
| `type` | string | 固定 `state` |
| `work_state` | string | `Idle` / `Working` / `Paused` |
| `power_mode` | string | `Work` / `Sleep` |
| `water_level` | int | 1~5 |
| `mode` | string | `Normal` / `Quick` / `Spin` |
| `fault_code` | int | 0~4 |
| `fault_text` | string | 故障英文标识 |
| `remaining_secs` | int | 剩余仿真秒 |
| `remaining_minutes` | int | 向上取整的分钟 |
| `display` | string | 数码管两位字符，如 `--`、`05`、`01` |
| `display_text` | string | 中文显示文本 |
| `current_action` | string | `Fill`/`Drain`/`Soak`/`Wash`/`Spin`/空 |
| `lid_open` | bool | 机盖状态 |
| `has_personalization` | bool | 是否保存过个性化 |
| `saved_water_level` | int | 已保存水位（无则 0） |
| `saved_mode` | string | 已保存模式（无则空） |

#### `buzzer`

```json
{"type":"buzzer","kind":"done|fault","audio":"/audio/done.wav"}
```

#### `notice`

```json
{"type":"notice","text":"休眠中，面板不可用，请先按电源键唤醒"}
```

### 2.2 浏览器 → Server

统一格式：

```json
{"cmd":"<命令>"}
```

| cmd | 说明 |
|-----|------|
| `press_start_pause` | 开始 / 暂停 / 继续 |
| `press_stop` | 停止当前任务 |
| `press_power` | 电源键：空闲进入休眠，休眠唤醒 |
| `press_water_level` | 水位 +1（循环 1~5，仅空闲可用） |
| `press_mode` | 模式循环 Normal→Quick→Spin（仅空闲可用） |
| `toggle_lid` | 机盖开/合 |
| `save_personalization` | 保存当前水位/模式 |
| `use_personalization` | 应用已保存设置（仅空闲可用） |
| `get_state` | 向当前连接补发一次 `state` |

未知命令会记录日志但不会断开连接。

## 3. 外设 WebSocket：`/spine/ws`

### 3.1 Server → 浏览器：`sim_state`

连接建立时发送一次；状态变化时广播。

| 字段 | 类型 | 说明 |
|------|------|------|
| `type` | string | 固定 `sim_state` |
| `water_level` | int | 0~5 |
| `water_progress` | double | 档内进度，约 -1~1 |
| `inlet_valve_open` | bool | 进水阀 |
| `drain_valve_open` | bool | 排水阀 |
| `motor_speed` | string | `Stop` / `Slow` / `Fast` |
| `motor_direction` | string | `Forward` / `Reverse` |
| `drum_rotating` | bool | 滚筒旋转传感器 |
| `power_mode` | string | `Work` / `Sleep` |
| `sim_motor_error` | bool | 模拟电机故障 |
| `sim_inlet_error` | bool | 模拟进水堵塞 |
| `sim_drain_error` | bool | 模拟排水堵塞 |
| `sim_time_ms` | int | 累计仿真毫秒 |

推送触发点：模拟开关/水位变化、阀门开关、电机启停/转向、电源模式变化、每次水位跨档。

### 3.2 浏览器 → Server

| 消息 | 说明 |
|------|------|
| `{"cmd":"get_state"}` | 补发一次 `sim_state` |
| `{"cmd":"set_water_level","value":0~5}` | 直接设置水位（休眠中会被拒绝，但会回推当前状态） |
| `{"cmd":"set_motor_error","value":true\|false}` | 模拟电机故障 |
| `{"cmd":"set_inlet_error","value":true\|false}` | 模拟进水堵塞 |
| `{"cmd":"set_drain_error","value":true\|false}` | 模拟排水堵塞 |

非法 JSON、缺少 `cmd`、参数类型错误、未知命令 → 仅向发送者回：

```json
{"type":"error","text":"invalid boolean value"}
```

### 3.3 与外设页的交互逻辑

- 页面顶部有“← 主页”“人机面板”链接与连接状态；
- 状态卡片显示两阀、电机（速度+方向）、滚筒、水位 0~5、电源模式、仿真时间；
- 水位按钮 0~5；休眠时禁用并提示；
- 三个模拟故障开关按钮；
- 断线 1.2 秒自动重连。

## 4. 连接与安全说明

- 两个 WebSocket 都挂在同一 HTTP 服务器上，路径精确匹配：
  - `/hmi/ws`
  - `/spine/ws`
- 页面均为内嵌字符串（`web_page.cpp`、`spine_page.cpp`、`home_page.cpp`），不依赖外部静态文件；
- 当前模拟程序面向本机/局域网演示，无鉴权与 TLS。若需要暴露到公网，应在外层增加反向代理、认证与 TLS。
- 浏览器通常要求用户先与页面交互一次才允许自动播放蜂鸣器音频。