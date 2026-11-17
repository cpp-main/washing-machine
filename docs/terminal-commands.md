# 终端命令

程序启动后，tbox main 提供 telnet 终端（默认 `127.0.0.1:20000`，见 `config/default.conf` 的 `telnetd.bind`）。

```bash
telnet 127.0.0.1 20000
# 或单条发送（注意 \r\n）
printf '/wash/hmi/press_power\r\n' | nc 127.0.0.1 20000
```

命令树根为 `/wash`，各模块在 `initShell()` 中挂载自己的节点。

## config

| 命令 | 说明 |
|------|------|
| `/wash/config/dump` | 以 JSON 输出当前生效配置 |
| `/wash/config/sim_time_scale` | 查看/设置仿真倍速（建议重启生效） |
| `/wash/config/sim_tick_ms` | 查看/设置仿真步进 |
| `/wash/config/fill_level_secs` | 每进一档水所需仿真秒 |
| `/wash/config/drain_full_secs` | 满水位排空所需仿真秒 |
| `/wash/config/wash_reverse_secs` | 揉洗换向周期 |
| `/wash/config/inlet_timeout_secs` | 进水防堵超时 |
| `/wash/config/drain_timeout_secs` | 排水防堵超时 |
| `/wash/config/motor_check_secs` | 电机启动检查延时 |
| `/wash/config/soak_stir_interval_secs` | 浸泡搅动间隔 |
| `/wash/config/soak_stir_duration_secs` | 浸泡单方向搅动时长 |
| `/wash/config/idle_sleep_secs` | 空闲休眠超时 |
| `/wash/config/http_bind` | HTTP/WS 监听地址（重启生效） |
| `/wash/config/audio_done_file` | 完成音文件路径 |
| `/wash/config/audio_fault_file` | 故障音文件路径 |

## http

| 命令 | 说明 |
|------|------|
| `/wash/http/dump` | 输出监听地址与是否启用 |

## hmi

| 命令 | 说明 |
|------|------|
| `/wash/hmi/press_water_level` | 水位 1→2→3→4→5→1（仅空闲、工作模式） |
| `/wash/hmi/press_mode` | 模式 正常洗→快洗→脱水→正常洗（仅空闲、工作模式） |
| `/wash/hmi/press_start_pause` | 开始/暂停/继续 |
| `/wash/hmi/press_stop` | 停止当前任务 |
| `/wash/hmi/press_power` | 空闲→休眠；休眠→唤醒；运行中忽略 |
| `/wash/hmi/save_personalization` | 保存当前水位/模式 |
| `/wash/hmi/use_personalization` | 应用已保存设置（仅空闲） |
| `/wash/hmi/lid_open true` | 打开机盖；`false` 合上 |
| `/wash/hmi/dump` | JSON 输出 HMI 状态 |

## spine

| 命令 | 说明 |
|------|------|
| `/wash/spine/sim/motor_error true` | 注入/取消电机故障（滚筒不转） |
| `/wash/spine/sim/inlet_error true` | 注入/取消进水堵塞（水位不涨） |
| `/wash/spine/sim/drain_error true` | 注入/取消排水堵塞（水位不降） |
| `/wash/spine/sim/water_level 3` | 直接设置水位 0~5（休眠中拒绝） |
| `/wash/spine/dump` | JSON 输出执行机构/传感器状态 |

## brain

| 命令 | 说明 |
|------|------|
| `/wash/brain/dump` | JSON：主状态、当前动作树、剩余时长、故障等 |
| `/wash/brain/graphviz_sm` | 主状态机 Graphviz DOT |
| `/wash/brain/graphviz_work` | 当前洗衣程序 Action 树 DOT |

示例：

```bash
printf '/wash/brain/graphviz_sm\r\n' | nc 127.0.0.1 20000
```

将输出粘贴到 Graphviz 在线工具可查看状态机/动作树。

## database

| 命令 | 说明 |
|------|------|
| `/wash/database/dump` | 输出 `has_settings` |
| `/wash/database/settings/dump` | 输出个性化设置文件、是否有保存值、保存内容 |

## recorder

`recorder` 没有终端命令，配置 `wash.recorder.filename` 后自动记录；路径为空则关闭。

## 常用组合

```bash
# 从默认休眠唤醒并启动一次快洗
printf '/wash/hmi/press_power\r\n' | nc 127.0.0.1 20000
printf '/wash/hmi/press_mode\r\n' | nc 127.0.0.1 20000   # Normal -> Quick
printf '/wash/hmi/press_start_pause\r\n' | nc 127.0.0.1 20000

# 观察状态
printf '/wash/brain/dump\r\n' | nc 127.0.0.1 20000
printf '/wash/spine/dump\r\n' | nc 127.0.0.1 20000
```