# 洗衣程序与故障

## 1. 洗衣模式

| 模式 | 标识 | 说明 |
|------|------|------|
| 正常洗 | `Normal` | 完整的浸泡 + 多段揉洗/漂洗 + 脱水 |
| 快洗 | `Quick` | 省略浸泡，缩短揉洗/脱水 |
| 脱水 | `Spin` | 只排水并脱水 |

模式由 HMI 的模式按钮循环切换，启动时由 `BrainImpl::startWork()` 读取并构造对应 `WashProgramAction`。

## 2. 程序流程

### 2.1 正常洗

```text
进水（到目标水位）
→ 浸泡 10 分钟（开始及每分钟：慢速正转 3 秒 + 反转 3 秒）
→ 揉洗 10 分钟
→ 排水
→ 进水
→ 揉洗 5 分钟
→ 排水
→ 脱水 5 分钟
→ 进水
→ 揉洗 5 分钟
→ 排水
→ 脱水 10 分钟
```

### 2.2 快洗

```text
进水 → 揉洗 5 分钟 → 排水 → 脱水 2 分钟
→ 进水 → 揉洗 2 分钟 → 排水 → 脱水 5 分钟
```

### 2.3 脱水

```text
排水 → 脱水 10 分钟
```

## 3. 步骤行为细节

### 3.1 进水 Fill

- 打开进水阀、关闭排水阀；
- 目标水位 = HMI 选择的水位（1~5）；
- 每档约 `fill_level_secs` 仿真秒（默认 60）；
- 水位达到目标即成功；
- 若水位超过 `inlet_timeout_secs` 没有上升 → 进水堵塞 02。

### 3.2 排水 Drain

- 关闭进水阀、打开排水阀；
- 水位降到 0 即成功；
- 满水排空约 `drain_full_secs`（默认 60 仿真秒），当前档位越低越快：
  `估算 = levels * drain_full_secs / 5`；
- 若水位超过 `drain_timeout_secs` 没有下降 → 排水堵塞 03。

### 3.3 浸泡 Soak

- 关闭两阀、停止电机；
- 开始时立即执行一次搅动，之后每 `soak_stir_interval_secs`（默认 60 仿真秒）一次；
- 每次搅动：慢速正转 `soak_stir_duration_secs`（默认 3 仿真秒）→ 慢速反转同样时长；
- 暂停/停止会取消定时器并立即停止搅动，恢复后立即再搅动一次；
- 浸泡总时长由程序决定（正常洗 10 分钟）。

### 3.4 揉洗 Wash

- 电机慢速正/反转交替，每 `wash_reverse_secs` 换向一次；
- 任一电机动作发生故障（开盖/滚筒不转）会阻塞整个揉洗步骤。

### 3.5 脱水 Spin

- 排水阀保持打开，排出残余水；
- 电机快速正转，持续程序指定时长；
- 排水阀在步骤结束时关闭。

### 3.6 显示

- 数码显示：整个程序剩余分钟数（当前步骤剩余 + 后续步骤计划时长，向上取整）；
- 当前动作：`Fill/Drain/Soak/Wash/Spin`，网页映射为中文。

## 4. 故障码

| 码 | 枚举 | 触发条件 | 消除方式 |
|----|------|----------|----------|
| 01 | `kLidOpen` | 电机启动时开盖，或电机运行中开盖 | 合盖后自动消除；机器保持暂停，按开始/暂停继续 |
| 02 | `kInletBlocked` | 进水阀打开超过 `inlet_timeout_secs` 水位未上升 | 水位上升后自动消除；保持暂停，按键继续 |
| 03 | `kDrainBlocked` | 排水阀打开超过 `drain_timeout_secs` 水位未下降 | 水位下降后自动消除；保持暂停，按键继续 |
| 04 | `kMotorFault` | 电机启动 `motor_check_secs` 后滚筒未转动；或运行中滚筒停转 | 按继续键清除；若故障仍在会再次触发 |

故障发生时：

1. 步骤 Action `block(Reason(code))`；
2. 动作树向上阻塞，Brain `raiseFault()`：记录故障、停止电机、保持堵塞对应的阀门打开；
3. 主状态机 Working → Paused；
4. HMI 显示两位故障码并播放故障音；
5. 01~03 由事件驱动自动消除（见 [brain](modules/brain.md#9-故障处理)），04 由继续键清除。

## 5. 故障演示

以下命令可直接通过 `nc` 逐条发送。机器启动后默认休眠，先按电源键唤醒；默认模式为正常洗。

### 01 盖子未合上

```bash
/wash/hmi/press_power
/wash/spine/sim/water_level 2
/wash/hmi/lid_open true
/wash/hmi/press_start_pause
# 等待进入 01
/wash/hmi/lid_open false
/wash/hmi/press_start_pause
```

### 02 进水堵塞

```bash
/wash/hmi/press_power
/wash/spine/sim/water_level 0
/wash/spine/sim/inlet_error true
/wash/hmi/press_start_pause          # 约 5 真实秒（5 仿真分钟）后 02
/wash/spine/sim/inlet_error false    # 水位上涨 → 自动消除
/wash/hmi/press_start_pause
```

### 03 排水堵塞

```bash
/wash/hmi/press_power
/wash/hmi/press_mode
/wash/hmi/press_mode                 # 正常洗 → 快洗 → 脱水
/wash/spine/sim/water_level 3
/wash/spine/sim/drain_error true
/wash/hmi/press_start_pause          # 约 1 真实秒后 03
/wash/spine/sim/drain_error false
/wash/hmi/press_start_pause
```

### 04 电机故障

```bash
/wash/hmi/press_power
/wash/spine/sim/water_level 5
/wash/spine/sim/motor_error true
/wash/hmi/press_start_pause          # 启动电机约 33ms（2 仿真秒）后 04
/wash/hmi/press_start_pause          # 继续键清除，但故障仍在会再次触发
/wash/spine/sim/motor_error false
/wash/hmi/press_start_pause
```

## 6. 电源与休眠对流程的影响

- 休眠时仿真时钟停止，水位/电机状态冻结；
- 休眠时 HMI 面板除电源键外不可用，Spine 的执行/模拟命令被拒绝；
- 运行中按电源键会被忽略，必须先停止任务。

## 7. 时间换算速查（默认 60 倍速）

| 仿真时间 | 真实时间 |
|----------|----------|
| 3 秒（搅动单方向） | 50 ms |
| 2 秒（电机检查） | 33 ms |
| 60 秒（1 分钟） | 1 秒 |
| 300 秒（5 分钟，进水超时） | 5 秒 |
| 600 秒（10 分钟） | 10 秒 |