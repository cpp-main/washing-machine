# spine 模块

源码：`src/wm/spine/spine.h`、`spine_impl.h/.cpp`、`spine_impl_shell.cpp`、`spine_page.h/.cpp`、`spine_web.cpp`

## 1. 职责

Spine 是被动的“执行与感知机构”抽象层，负责：

- 维护仿真时钟；
- 根据阀门/电机状态推进水位模型；
- 提供传感器读数（水位、滚筒旋转、阀门状态、电机速度/方向、电源模式）；
- 接收执行命令（开关阀、启停电机）；
- 在传感器状态变化时通过 `Spine::Parent` 上报给 `App`，由 `App` 转给 Brain 转换为事件；
- 提供外设页面 `/spine` 与 WebSocket `/spine/ws`，用于观察和注入模拟故障。

Spine 不知道洗衣规则，也不做故障判定；它只提供“世界状态”。

## 2. 对外接口（`Spine`）

### 2.1 感知

```cpp
int waterLevel() const;              // 0（空）~5（满）
bool isDrumRotating() const;         // 电机在转且没有模拟电机故障
bool isInletValveOpen() const;
bool isDrainValveOpen() const;
MotorSpeed motorSpeed() const;       // Stop / Slow / Fast
MotorDirection motorDirection() const; // Forward / Reverse
PowerMode powerMode() const;
```

### 2.2 执行

```cpp
void setInletValve(Valve);   // Open / Close
void setDrainValve(Valve);
void startMotor(MotorSpeed, MotorDirection);
void stopMotor();
void setPowerMode(PowerMode);
```

### 2.3 仿真时钟与估算

```cpp
uint64_t simTimeMs() const;              // 累计仿真毫秒
uint32_t tickMs() const;                 // 真实步进毫秒
int timeScale() const;                   // 仿真倍速
uint32_t estimateFillSecs(int levels);   // 各档进水估算
uint32_t estimateDrainSecs(int levels);  // 当前档位排空估算
```

`estimateFillSecs = levels * fill_level_secs`；
`estimateDrainSecs = (levels * drain_full_secs + 4) / 5`（按 5 档排空时间线性折算）。

## 3. 内部状态

| 成员 | 含义 |
|------|------|
| `time_scale_` | 1 真实秒 = N 仿真秒 |
| `tick_ms_` | 定时器周期（真实毫秒） |
| `fill_level_secs_` | 进一档水的仿真秒数 |
| `drain_full_secs_` | 满水位排空的仿真秒数 |
| `sim_time_ms_` | 累计仿真时间 |
| `water_progress_` | 档位之间的进度，范围约 `[-1, 1]` |
| `water_level_` | 整数水位 0~5 |
| `inlet_valve_open_` / `drain_valve_open_` | 阀门状态 |
| `motor_speed_` / `motor_direction_` | 电机状态 |
| `sim_motor_error_` / `sim_inlet_error_` / `sim_drain_error_` | 模拟故障开关 |
| `power_mode_` | 工作/休眠 |
| `ws_server_` / `ws_clients_` | 外设页 WebSocket |

## 4. 仿真时钟与水位模型

### 4.1 时钟推进

`tick_timer_` 每 `tick_ms_` 真实毫秒触发一次 `onTick()`：

```text
delta_sim_ms = tick_ms * time_scale
sim_time_ms += delta_sim_ms
updateWater(delta_sim_ms)
```

默认 `100ms × 60 = 6000` 仿真毫秒 / tick，即每 tick 推进 6 仿真秒。

### 4.2 水位变化

```text
delta_level = 0
if (进水阀打开 && !sim_inlet_error)
    delta_level += delta_sim_ms / (fill_level_secs * 1000)
if (排水阀打开 && !sim_drain_error)
    delta_level -= delta_sim_ms * 5 / (drain_full_secs * 1000)

water_progress += delta_level

while (water_progress >= 1 && level < 5):
    water_progress -= 1
    level += 1
    log / 发布水位事件 / 推送外设页状态

while (water_progress <= -1 && level > 0):
    water_progress += 1
    level -= 1
    log / 发布水位事件 / 推送外设页状态

把超出 0/5 的 water_progress 截断为 0
```

特点：

- 双阀同时打开时按差值叠加；
- 水位按“档”量化，但 `water_progress_` 保留档内进度，外设页可用于显示平滑进度；
- 每跨过一档才产生一次 `kWaterLevelChanged` 事件与 WebSocket 推送。

### 4.3 电源模式

- `Sleep`：停止 tick 定时器、停止电机、关闭两个阀门；所有执行命令与传感器设置被拒绝；
- `Work`：启动 tick 定时器。

上电默认 `Sleep`。Brain 的主状态机初始状态也是 `Sleeping`。

## 5. 执行机构行为

### 5.1 阀门

`setInletValve` / `setDrainValve`：

- 休眠时忽略；
- 状态未变化时直接返回；
- 变化时更新成员、打印日志、写 recorder、推送外设页状态。

打开阀门只改变状态，水位变化由下一次 tick 的 `updateWater()` 完成。

### 5.2 电机

`startMotor(speed, direction)`：

- `speed == Stop` 等价 `stopMotor()`；
- 休眠时忽略；
- 相同速度/方向直接返回；
- 更新状态、记录日志、推送滚筒旋转状态（如变化）与外设页状态。

`stopMotor()`：已在停止状态直接返回，否则更新状态、记录日志、推送。

`isDrumRotating()`：

```cpp
return motor_speed_ != Stop && !sim_motor_error_;
```

即电机“命令转动”且没有注入电机故障时，滚筒传感器才报告转动。

## 6. 传感器上报

Spine 不直接发布事件，也不直接调用 Brain，而是通过 `Spine::Parent` 向 `App` 上报：

```cpp
class Spine::Parent {
  virtual void on_Spine_waterLevelChanged(int level) = 0;
  virtual void on_Spine_drumRotationChanged(bool is_rotating) = 0;
};
```

```cpp
publishWaterLevelChanged():
    parent_.on_Spine_waterLevelChanged(water_level_);

publishDrumRotationIfChanged(old):
    如果 isDrumRotating() != old:
        parent_.on_Spine_drumRotationChanged(is_rotating);
```

`App` 实现 `Spine::Parent`，把上报原样转给 `BrainImpl::onWaterLevelChanged()` /
`onDrumRotationChanged()`。`BrainImpl` 再把这些回调转换为 `kWaterLevelChanged` /
`kDrumRotationChanged` 事件，广播给动作订阅者。这样事件总线的所有权保持在 Brain 内，
Spine 只负责“报告物理事实”，并且不依赖 Brain 模块。

## 7. 模拟故障

终端或外设页可设置三个开关：

| 开关 | 效果 |
|------|------|
| `sim_motor_error` | `isDrumRotating()` 永远为 false；电机故障动作（04）会触发 |
| `sim_inlet_error` | 即使进水阀打开，水位也不上涨；进水动作超时（02） |
| `sim_drain_error` | 即使排水阀打开，水位也不下降；排水动作超时（03） |

`setSimWaterLevel(int)` 直接设置水位：

- 休眠时拒绝，并推送一次状态让页面回弹；
- 取值限制在 0~5，`water_progress_` 归零；
- 更新后记录日志、发布水位事件、推送外设页状态。

模拟开关变化时也会推送外设页状态；电机故障会通过滚筒传感器状态变化触发事件。

## 8. 外设页面与 WebSocket

- 页面 `/spine`：由 `SpineImpl::startWeb()` 注册到 App 的 HTTP 服务；
- WebSocket `/spine/ws`：独立 `WsServer`，与 HMI 的 WS 并存。
- 状态推送时机：
  - 客户端连接时；
  - `setSim*` 开关/水位变化；
  - 阀门开关；
  - 电机启停/转向；
  - 电源模式变化；
  - 每次水位跨档。
- 若当前没有客户端，`broadcastState()` 直接返回，不构造 JSON。

消息字段与命令见 [web-api.md](../web-api.md#外设页面-spine)。

## 9. 终端命令

| 命令 | 说明 |
|------|------|
| `/wash/spine/sim/motor_error <bool>` | 注入/取消电机故障 |
| `/wash/spine/sim/inlet_error <bool>` | 注入/取消进水堵塞 |
| `/wash/spine/sim/drain_error <bool>` | 注入/取消排水堵塞 |
| `/wash/spine/sim/water_level <0~5>` | 直接设置水位 |
| `/wash/spine/dump` | JSON 输出当前执行机构/传感器状态 |

## 10. 诊断字段（`/wash/spine/dump`）

包含：仿真时间、水位、滚筒旋转、两阀状态、电机速度/方向、三个模拟开关、电源模式、仿真倍速/步进、进排水参数、档内进度、网页客户端数。