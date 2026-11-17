# 配置参考

配置文件：`config/default.conf`，由 tbox main 通过 `-c` 指定：

```bash
./src/washing_machine -c ./config/default.conf
```

> 该文件是**严格 JSON**，不能写注释。下面的字段说明请对照本文档或 [modules/config.md](modules/config.md)。

## 1. 完整默认配置

```json
{
  "log": {
    "stdout": {
      "enable": true,
      "enable_color": true,
      "levels": { "tbox.main": 5, "tbox.loop_wdog": 7, "wash": 7, "": 4 }
    },
    "files": {
      "main": {
        "enable": true,
        "enable_color": true,
        "enable_sync": false,
        "path": "/tmp/washing_machine/log/",
        "prefix": "wm_main",
        "max_size": 10000,
        "levels": { "tbox.main": 5, "tbox.loop_wdog": 7, "wash": 7, "": 4 }
      }
    }
  },

  "telnetd": {
    "bind": "127.0.0.1:20000"
  },

  "wash": {
    "config": {
      "sim_time_scale": 60,
      "sim_tick_ms": 100,
      "fill_level_secs": 60,
      "drain_full_secs": 60,
      "wash_reverse_secs": 60,
      "inlet_timeout_secs": 300,
      "drain_timeout_secs": 60,
      "motor_check_secs": 2,
      "soak_stir_interval_secs": 60,
      "soak_stir_duration_secs": 3,
      "idle_sleep_secs": 600,
      "http_bind": "0.0.0.0:18080",
      "audio_done_file": "./res/audio/done.wav",
      "audio_fault_file": "./res/audio/fault.wav"
    },

    "recorder": {
      "filename": "/tmp/washing_machine/log/wm_record.log"
    },

    "database": {
      "settings": {
        "filename": "/tmp/washing_machine/data/settings.json"
      }
    }
  }
}
```

## 2. 顶层节点

| 节点 | 说明 |
|------|------|
| `log` | tbox 日志输出（stdout 与文件）。`levels` 中 `wash` 为业务日志级别，`""` 为其他模块 |
| `telnetd.bind` | 终端监听地址；`0.0.0.0:20000` 可供局域网访问 |
| `wash` | 本程序 App 的配置根节点，名称来自 `App` 模块名 `wash` |

## 3. `wash.config` 字段

详细语义见 [modules/config.md](modules/config.md#2-配置数据结构)。这里补充调参影响：

| 字段 | 调大后的效果 |
|------|--------------|
| `sim_time_scale` | 仿真更快，所有“仿真秒”在真实时间上更短 |
| `sim_tick_ms` | 仿真刷新更慢（每 tick 推进的仿真时间更多，但粒度更粗） |
| `fill_level_secs` | 进水更慢，进水动作与估算剩余时间变长 |
| `drain_full_secs` | 满水排空更慢 |
| `wash_reverse_secs` | 揉洗正/反转切换更慢 |
| `inlet_timeout_secs` | 进水堵塞判定更宽松 |
| `drain_timeout_secs` | 排水堵塞判定更宽松 |
| `motor_check_secs` | 电机启动后等待更久才判定 04 故障 |
| `soak_stir_interval_secs` | 浸泡搅动间隔更长 |
| `soak_stir_duration_secs` | 每次搅动正/反转各持续更久 |
| `idle_sleep_secs` | 空闲自动休眠更晚 |
| `http_bind` | 空串关闭网页；否则为 `IP:PORT` |
| `audio_*_file` | 蜂鸣器音频文件路径（相对于程序运行目录） |

### 仿真倍速

所有规则时长都以仿真秒表示。真实等待：

```text
真实秒 = 仿真秒 / sim_time_scale
```

默认 `sim_time_scale = 60`：

- 1 真实秒 = 1 仿真分钟；
- 正常洗约 45 真实秒完成；
- 快洗约 15 真实秒完成；
- 进水堵 5 仿真分钟 → 5 真实秒触发 02；
- 电机检查 2 仿真秒 → 约 33ms。

若想按真实时间观察，设置为 `1`（所有“分钟”即真实分钟）。

### 旧配置键

历史键 `hmi_http_bind` 仍兼容：当 `http_bind` 为默认值且存在 `hmi_http_bind` 时，优先使用旧键。新配置请统一使用 `http_bind`。

## 4. `wash.recorder`

| 字段 | 说明 |
|------|------|
| `filename` | 操作记录文件路径；空串表示关闭 |

写入内容与格式见 [modules/recorder.md](modules/recorder.md)。

## 5. `wash.database.settings`

| 字段 | 说明 |
|------|------|
| `filename` | 个性化设置 JSON 文件路径；空串表示不持久化 |

加载/保存机制见 [modules/database.md](modules/database.md)。

## 6. 配置读取方式

- `config` 模块在 `onInit` 中解析并校验；
- `spine` 在自身 `onInit` 中缓存仿真参数；
- `brain` 与动作在需要时通过 `AppContext::config()` / `BrainContext::config()` 直接读取；
- 运行中可通过 `/wash/config/dump` 查看当前值；通过 `/wash/config/<field>` 修改，但多数定时器/动作已创建，建议重启后生效。

## 7. 常见调整

- **只想看网页**：保留 `http_bind`，忽略 telnet。
- **关闭网页**：`"http_bind": ""`，HMI/Spine 会在启动日志中提示跳过网页。
- **端口冲突**：修改 `http_bind` 或 `telnetd.bind`。
- **更快演示**：提高 `sim_time_scale`（例如 120），或缩短各 `*_secs`。
- **关闭个性化持久化**：把 `database.settings.filename` 置空。
- **关闭操作记录**：把 `recorder.filename` 置空。