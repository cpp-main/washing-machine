# washing_machine

[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

基于 [cpp-tbox](https://github.com/cpp-main/cpp-tbox) 框架实现的洗衣机模拟程序。

- 框架风格参考 `control_center-1`：`App + AppContext + SubModule + Parent` 的父子模块委派模式；
- **brain 重点参考 `wlabs-cc/control_center/src/brain`**：顶层主状态机使用 cpp-tbox `modules/flow` 的 `StateMachine`，
  工作流程用 `EventAction` 组装，操作记录用 `Recorder` 落盘；
- 构建方式参考 `protocal-adapter`：`apps.cpp` 注册 App、子模块编译为静态库、`config/default.conf` 配置、Makefile 构建。

程序由七个同级的子模块组成：

| 模块 | 职责 |
|------|------|
| **config** | 配置加载：仿真倍速、仿真步进、进排水时间、洗衣规则参数等 |
| **http** | HTTP 服务：统一监听端口，提供主页 `/`、HMI 页面 `/hmi`、外设页面 `/spine` 及两个 WebSocket 通道 |
| **hmi** | 人机交互：网页面板页面与 WebSocket、终端按钮、蜂鸣器音频、显示器与指示灯、开盖传感器 |
| **spine** | 执行与感知机构：水位传感器、滚筒旋转传感器、电机、进水阀、排水阀；外设页面 `/spine` |
| **brain** | 工作调度：主状态机（空闲中 / 工作中 / 暂停中 / 休眠中）、基于 EventAction 的洗衣流程、电源模式、故障检测与自恢复 |
| **database** | 数据存储：`settings` 子模块持久化用户个性化设置 |
| **recorder** | 操作记录：洗衣机关键操作按级别异步写入日志文件 |

所有外设都用日志、终端命令或网页界面模拟：

- 蜂鸣器、数码显示器、指示灯、电机、阀门 → 日志打印；
- 按钮、机盖开合、器件故障 → 终端命令；
- 电机动作会同时改变“滚筒旋转传感器”的值，阀门动作会同时改变水位传感器的值。

---

## 构建

依赖已构建安装的 cpp-tbox（默认位于 `$HOME/.tbox`，即 `STAGING_DIR=$HOME/.tbox`）。

```bash
cd src
make
```

生成可执行文件 `src/washing_machine`。

```bash
make clean      # 清理中间文件
make distclean  # 清理可执行文件与静态库
```

## 运行

```bash
./run.sh
```

或手动构建并运行：

```bash
cd washing_machine      # 工程根目录
./src/washing_machine -c ./config/default.conf
```

启动后：

- **默认处于休眠模式**，先按一次电源键唤醒；
- 终端调试端口：`127.0.0.1:20000`（可在 `config/default.conf` 中修改 `telnetd.bind`）；
- 网页主页：<http://127.0.0.1:18080/>，可跳转到 HMI 面板 `/hmi` 与外设页面 `/spine`（可在 `wash.config.http_bind` 中修改监听地址）。

```bash
telnet 127.0.0.1 20000
# 或直接发送单条命令（默认休眠，先唤醒）：
printf '/wash/hmi/press_power\r\n' | nc 127.0.0.1 20000
printf '/wash/hmi/press_start_pause\r\n' | nc 127.0.0.1 20000
```

> 请在工程根目录下运行，以便正确找到 `res/audio/` 下的提示音文件。
> 本仿真默认开启 60 倍速（`wash.config.sim_time_scale = 60`），即 1 秒真实时间 = 1 分钟仿真时间。
> 正常洗约需 45 秒、快洗约需 15 秒真实时间即可跑完。

---

## 终端命令

### Config

| 命令 | 说明 |
|------|------|
| `/wash/config/dump` | 以 JSON 输出当前生效的配置 |
| `/wash/config/sim_time_scale` | 查看/修改仿真倍速（修改后需重启生效） |
| `/wash/config/fill_level_secs` 等 | 查看/修改对应配置项（修改后需重启生效） |

### HMI（按钮与开盖模拟）

| 命令 | 说明 |
|------|------|
| `/wash/hmi/press_water_level` | 按一次水位选择按钮，1→2→3→4→5→1 循环 |
| `/wash/hmi/press_mode` | 按一次模式按钮，正常洗→快洗→脱水→正常洗 循环 |
| `/wash/hmi/press_start_pause` | 按开始/暂停按钮 |
| `/wash/hmi/press_stop` | 按停止按钮，停止当前洗衣任务 |
| `/wash/hmi/press_power` | 按电源键：空闲时休眠，休眠时唤醒 |
| `/wash/hmi/save_personalization` | 保存当前水位与模式为个性化设置 |
| `/wash/hmi/use_personalization` | 应用已保存的个性化设置（仅空闲中可用） |
| `/wash/hmi/lid_open true` | 打开机盖（`false` 为合上）；状态变化时 HMI 上报给 App，再转发给 Brain。仅在电机动作期间会触发 01 故障 |
| `/wash/hmi/dump` | 以 JSON 输出 HMI 状态 |

### Spine（传感器与故障模拟）

| 命令 | 说明 |
|------|------|
| `/wash/spine/sim/motor_error true` | 电机故障：电机不转动，旋转传感器检测不到转动 |
| `/wash/spine/sim/inlet_error true` | 进水堵塞：进水阀打开后水位不上升 |
| `/wash/spine/sim/drain_error true` | 排水堵塞：排水阀打开后水位不下降 |
| `/wash/spine/sim/water_level 3` | 直接设置水位传感器为 3 档（0~5，0 为空） |
| `/wash/spine/dump` | 以 JSON 输出执行机构与传感器状态 |

### Brain

| 命令 | 说明 |
|------|------|
| `/wash/brain/dump` | 以 JSON 输出主状态、当前动作树、剩余时长、故障码 |
| `/wash/brain/graphviz_sm` | 以 Graphviz DOT 输出主状态机 |
| `/wash/brain/graphviz_work` | 以 Graphviz DOT 输出当前洗衣程序 Action 树 |

例如可以把输出粘贴到 Graphviz 在线工具中查看状态机与 Action 树：

```bash
printf '/wash/brain/graphviz_sm\r\n' | nc 127.0.0.1 20000
```

---

## 网页（HTTP + WebSocket）

HTTP 服务由 App 的 `http` 模块统一提供（配置项 `wash.config.http_bind`）。浏览器访问：

```
http://<设备IP>:18080/          # 主页：跳转到 HMI 面板与外设页面
http://<设备IP>:18080/hmi       # 人机交互面板
http://<设备IP>:18080/spine     # 外设页面
```

### HMI 面板 `/hmi`

界面提供：

- 开始/暂停/继续按钮（故障未解除时禁用）；
- 停止按钮：停止当前洗衣任务并回到空闲；
- 电源按钮：空闲时进入休眠，休眠时唤醒；
- 电源模式显示：工作模式 / 休眠模式；
- 休眠时数码显示、指示灯、按钮全部关闭，仅电源按钮可用；
- 当前动作显示：加水、排水、浸泡、揉搓、脱水等；
- 水位选择按钮（1~5 档指示灯）；
- 模式选择按钮（正常洗 / 快洗 / 脱水指示灯）；
- 两位数码显示：剩余分钟或故障码；
- 状态显示：工作中 / 暂停中 / 空闲中 / 休眠中、机盖状态、电源模式；
- 蜂鸣器：洗衣完成、发生故障时由网页播放对应的音频文件；
- 个性化设置：保存当前水位/模式，或一键应用已保存的个性化设置；
- 机盖开 / 合模拟按钮。

WebSocket 地址为 `ws://<设备IP>:18080/hmi/ws`，消息均为 JSON：

- 服务端 → 浏览器：`{"type":"state", ...}`（含 `power_mode: Work|Sleep`）、`{"type":"buzzer","kind":"done|fault","audio":"/audio/done.wav"}`、`{"type":"notice","text":"..."}`；
- 浏览器 → 服务端：`{"cmd":"press_start_pause"}`、`{"cmd":"press_stop"}`、`{"cmd":"press_power"}`、`{"cmd":"press_water_level"}`、`{"cmd":"press_mode"}`、`{"cmd":"save_personalization"}`、`{"cmd":"use_personalization"}`、`{"cmd":"toggle_lid"}`、`{"cmd":"get_state"}`。

### 外设页面 `/spine`

用于查看和模拟执行机构与传感器：

- 状态显示：进水阀、排水阀、电机（速度 + 方向）、滚筒旋转、水位（0~5 档）、电源模式、仿真时间；
- 设置水位：0~5 档按钮（休眠模式下不可用）；
- 模拟故障：电机故障（滚筒不转）、进水堵塞、排水堵塞三个开关；
- 与终端命令 `sim/*` 等价，页面操作会同步反映到日志与洗衣逻辑。

WebSocket 地址为 `ws://<设备IP>:18080/spine/ws`：

- 服务端 → 浏览器：连接建立或状态变化时推送 `{"type":"sim_state", ...}`，字段包括
  `water_level`、`water_progress`、`inlet_valve_open`、`drain_valve_open`、
  `motor_speed`（Stop/Slow/Fast）、`motor_direction`（Forward/Reverse）、`drum_rotating`、
  `power_mode`（Work/Sleep）、`sim_motor_error`、`sim_inlet_error`、`sim_drain_error`、`sim_time_ms`；
- 浏览器 → 服务端：`{"cmd":"get_state"}`、`{"cmd":"set_water_level","value":0~5}`、
  `{"cmd":"set_motor_error","value":bool}`、`{"cmd":"set_inlet_error","value":bool}`、
  `{"cmd":"set_drain_error","value":bool}`。

原有终端命令全部保留，两种操作方式可以同时使用。

## 电源模式

洗衣机有工作模式和休眠模式：

- **默认上电后处于休眠模式**，按电源键唤醒后才能操作面板；
- **进入休眠**：
  - 空闲状态超过 `idle_sleep_secs` 仿真秒（默认 600，即 10 分钟）自动进入；实际等待 = `idle_sleep_secs / sim_time_scale` 秒；
  - 空闲状态下操作面板（水位、模式、个性化、机盖等）会重置休眠计时；
  - 空闲状态下按电源键立即进入；
- **退出休眠**：按电源键唤醒，回到空闲状态；
- 工作 / 暂停状态下按电源键会被忽略；
- 休眠期间：
  - 电机停止、进水阀/排水阀关闭，仿真时钟暂停，水位保持不变；
  - 电机、阀门、传感器控制全部不响应；
  - HMI 数码显示、指示灯、按钮关闭，仅电源键可用；
  - 网页面板除“唤醒”电源按钮外全部禁用；
- Brain 主状态机新增 `Sleeping` 状态，通过 `Spine::setPowerMode(PowerMode)` 下发电源模式。

### 蜂鸣器音频文件

- `res/audio/done.wav`：洗衣完成提示音；
- `res/audio/fault.wav`：故障提示音；
- 文件由 HTTP 服务提供：`/audio/done.wav`、`/audio/fault.wav`；
- 可通过 `tools/gen_audio.py` 重新生成：

```bash
python3 tools/gen_audio.py
```

> 浏览器通常要求用户先与页面交互一次后才允许自动播放音频；点击过任意按钮后即可正常播放。
> 若 `http_bind` 为空字符串，则关闭整个网页界面（主页、HMI、外设页），仅保留终端操作。

### 个性化设置

- 在空闲状态下选择好水位与模式，点击“保存个性化”，当前选择会写入 `database.settings`；
- 点击“使用个性化”，水位与模式会切换为已保存的值（仅空闲状态可用）；
- 已保存的值会显示在网页“个性化设置”卡片中；
- 设置持久化文件默认为 `/tmp/washing_machine/settings.json`：

```json
{
  "personalization": {
    "water_level": 3,
    "mode": "Quick"
  }
}
```

> 个性化设置独立成 `personalization` 项，后续可在顶层继续增加
> `language`、`server`、`timezone` 等其它设置。
> 写入方式参考 `app_common::WriteStringToFileSafety()`，并封装在 `common/util.h` 的
> `WriteStringToFileSafety()` 中：先写 `.tmp` 临时文件，
> 开启同步落盘后原子 rename，失败时重试 3 次。
> 设置保存采用异步方式：修改后先更新内存，10ms 内合并多次修改，
> 再由线程池调用 `WriteStringToFileSafety()` 落盘，不阻塞事件循环。
>
> 业务逻辑与持久化数据统一使用英文标识（`Idle/Working/Paused`、`Normal/Quick/Spin`、
> `Fill/Drain/Soak/Wash/Spin`、`LidOpen/InletBlocked/DrainBlocked/MotorFault`）；
> 网页与终端等交互界面负责映射为中文显示。

- 程序重启后会自动加载该文件；文件缺失或格式错误时视为“未保存”；
- 可通过 `/wash/database/settings/dump` 查看当前设置。

---

## 洗衣规则

### 正常洗

放水 → 浸泡 10 分钟 → 揉洗 10 分钟 → 排水 → 进水 → 揉洗 5 分钟 → 排水 →
脱水 5 分钟 → 进水 → 揉洗 5 分钟 → 排水 → 脱水 10 分钟

### 快洗

放水 → 揉洗 5 分钟 → 排水 → 脱水 2 分钟 → 进水 → 揉洗 2 分钟 → 排水 → 脱水 5 分钟

### 脱水

排水 → 脱水 10 分钟

说明：

- “放水”指进水到用户通过水位按钮选择的档位；
- 机盖只在电机动作（揉搓、脱水）期间关注：加水、排水、浸泡期间打开/合上机盖不触发 01 故障；
- 进水不是瞬时的：每档水位约需 1 分钟（默认 `fill_level_secs = 60`）；
- 排水也不是瞬时的：满水位（5 档）排空约需 1 分钟（默认 `drain_full_secs = 60`），
  当前水位越低排得越快，例如 2 档排水约需 24 秒；
- “揉洗”时电机慢速正转/反转交替（默认每 60 仿真秒换向一次）；
- “脱水”时电机快速正转，且排水阀保持打开以排出残余水；
- 数码显示器显示整个程序剩余时长的分钟数（向上取整）。

## 故障码

| 码 | 含义 | 触发条件 | 消除方式 |
|----|------|----------|----------|
| 01 | 盖子未合上 | 准备启动电机时，或电机转动过程中，机盖被打开；仅“揉搓/脱水”等电机动作关注机盖 | 合上机盖后自动消除，机器保持暂停中，按开始/暂停键继续 |
| 02 | 进水堵塞 | 打开进水阀 5 分钟水位未上升（故障期间保持进水阀打开） | 水位上升后自动消除，机器进入暂停，按开始/暂停键继续 |
| 03 | 排水堵塞 | 打开排水阀 1 分钟水位未下降（故障期间保持排水阀打开） | 水位下降后自动消除，机器进入暂停，按开始/暂停键继续 |
| 04 | 电机故障 | 启动电机 2 秒后未检测到滚筒转动 | 按开始/暂停（继续）键清除；若故障仍在，会再次触发 |

发生故障时：当前步骤 Action 调用 `block()`，主状态机由“工作中”进入“暂停中”；
数码显示器显示故障码，蜂鸣器发出故障提示音，电机停止。
01~03 自动消除后机器仍停留在暂停中，按开始/暂停键继续；04 通过继续键直接清除并继续运行。

---

## 故障演示

以下命令通过 `nc` 或 `telnet` 逐条发送。机器启动后默认处于休眠，每个演示开始前先按电源键唤醒；
默认模式为“正常洗”，可先按模式按钮切换到快洗。

### 01 盖子未合上

```bash
/wash/hmi/press_power                # 从默认休眠唤醒
/wash/spine/sim/water_level 2        # 跳过进水，便于快速进入揉洗
/wash/hmi/lid_open true
/wash/hmi/press_start_pause          # 启动，进入揉洗前检测到机盖打开 → 01
# ... 等待蜂鸣器与 [DISPLAY] [01] ...
/wash/hmi/lid_open false             # 自动消除 → 保持暂停
/wash/hmi/press_start_pause          # 继续
```

### 02 进水堵塞

```bash
/wash/hmi/press_power                # 从默认休眠唤醒
/wash/spine/sim/water_level 0
/wash/spine/sim/inlet_error true
/wash/hmi/press_start_pause          # 约 5 秒（5 仿真分钟）后触发 02
/wash/spine/sim/inlet_error false    # 水位上升 → 自动消除 → 暂停
/wash/hmi/press_start_pause          # 继续
```

### 03 排水堵塞

```bash
/wash/hmi/press_power                # 从默认休眠唤醒
/wash/hmi/press_mode                 # 正常洗 → 快洗
/wash/hmi/press_mode                 # 快洗 → 脱水
/wash/spine/sim/water_level 3
/wash/spine/sim/drain_error true
/wash/hmi/press_start_pause          # 约 1 秒（1 仿真分钟）后触发 03
/wash/spine/sim/drain_error false    # 水位下降 → 自动消除 → 暂停
/wash/hmi/press_start_pause          # 继续
```

### 04 电机故障

```bash
/wash/hmi/press_power                # 从默认休眠唤醒
/wash/spine/sim/water_level 5        # 跳过进水
/wash/spine/sim/motor_error true
/wash/hmi/press_start_pause          # 启动电机 2 仿真秒后触发 04
/wash/hmi/press_start_pause          # 继续键清除，但故障仍在，会再次触发
/wash/spine/sim/motor_error false
/wash/hmi/press_start_pause          # 清除并正常继续
```

---

## 配置

`config/default.conf`：

```json
{
  "log": { "stdout": { "enable": true, "levels": { "wash": 7 } } },
  "telnetd": { "bind": "127.0.0.1:20000" },

  "wash": {
    "config": {
      "sim_time_scale": 60,      // 仿真倍速：1 真实秒 = sim_time_scale 仿真秒
      "sim_tick_ms": 100,        // 仿真步进（真实毫秒）
      "fill_level_secs": 60,     // 每进一档水所需仿真秒（约 1 分钟/档）
      "drain_full_secs": 60,     // 满水位(5档)排空所需仿真秒（约 1 分钟排完）
      "wash_reverse_secs": 60,   // 揉洗时电机换向周期（仿真秒）
      "inlet_timeout_secs": 300, // 进水超时（5 分钟）
      "drain_timeout_secs": 60,  // 排水超时（1 分钟）
      "motor_check_secs": 2,     // 电机启动后检测转动的延时
      "soak_stir_interval_secs": 60, // 浸泡时搅动间隔（仿真秒）
      "soak_stir_duration_secs": 3,  // 浸泡时单方向搅动时长（仿真秒）
      "idle_sleep_secs": 600,    // 空闲休眠超时（仿真秒，10 分钟；实际等待 = 600 / sim_time_scale）
      "http_bind": "0.0.0.0:18080", // HTTP/WebSocket 监听地址，留空则关闭所有网页
      "audio_done_file": "./res/audio/done.wav",  // 完成提示音
      "audio_fault_file": "./res/audio/fault.wav" // 故障提示音
    },

    "recorder": {
      "filename": "/tmp/washing_machine/wash_record.log"  // 操作记录文件，留空则关闭
    },

    "database": {
      "settings": {
        "filename": "/tmp/washing_machine/settings.json"  // 个性化设置持久化文件
      }
    }
  }
}
```

> `config` 模块在初始化时统一加载以上参数，`spine` / `brain` 通过 `AppContext::config()` 读取。
> 运行时可执行 `/wash/config/dump` 查看当前生效配置。

> 若想更接近真实时间，可将 `time_scale` 设为 `1`，此时规则中的分钟数即真实分钟。

### 操作记录

`recorder` 将以下操作按级别写入 `recorder.filename` 指定的文件：

- 程序启动/退出、程序开始/完成、状态机变化、故障发生/消除；
- 按钮操作、水位/模式选择、蜂鸣器提示；
- 电机启停与转向、阀门开关、水位变化、机盖开合、故障模拟开关；
- 每个 Step Action 的开始/成功/阻塞/暂停/恢复。

文件格式为 `级别 时间戳 内容`，级别包括 `E`(error)、`W`(warn)、`I`(important)、`I`(info)、`D`(debug)，并带终端颜色。

```bash
tail -f /tmp/washing_machine/wash_record.log
```

---

## 代码结构

```
washing_machine/
├── config/default.conf
├── res/audio/
│   ├── done.wav               # 完成提示音
│   └── fault.wav              # 故障提示音
├── tools/gen_audio.py         # 重新生成提示音文件
└── src/
    ├── Makefile                 # 链接可执行文件
    ├── apps.cpp                 # tbox main 的 App 注册入口
    ├── build_time.cpp           # 构建时间（每次 make 重新编译）
    └── wm/
        ├── Makefile             # 编译 libwm.a
        ├── app.h/.cpp           # 主程序：模块装配、事件转发、故障集合
        ├── app_context.h        # 依赖注入接口
        ├── sub_module.h/.cpp    # 子模块基类（持有 AppContext，含 dump 终端节点）
        ├── http/
        │   ├── http_service.h       # HttpService 接口（isRunning / server）
        │   ├── http_service_impl.h/.cpp  # App 级 HTTP 服务模块（/wash/http）
        │   └── home_page.h/.cpp     # 内嵌主页（跳转 HMI / 外设页面）
        ├── misc/
        │   ├── create.h/.cpp        # 工厂函数 Create(ctx)
        │   ├── config.h             # 应用配置数据结构
        │   ├── config_impl.h/.cpp   # 配置加载模块（/wash/config）
        │   ├── recorder.h           # 操作记录接口
        │   └── recorder_impl.h/.cpp # 基于 WorkThread 的异步文件记录器
        ├── database/
        │   ├── database.h           # 数据存储接口
        │   ├── database_impl.h/.cpp # 数据存储模块（/wash/database）
        │   ├── settings.h           # 设置项接口（含个性化洗衣偏好）
        │   └── settings_impl.h/.cpp # 设置持久化实现（JSON 文件，/wash/database/settings）
        ├── common/
        │   ├── types.h/.cpp         # WashMode / WorkState
        │   ├── fault_code.h/.cpp    # 故障码
        │   ├── display_name.h/.cpp  # 交互显示 / recorder 中文名称
        │   └── util.h/.cpp          # WriteStringToFileSafety 等通用工具
        ├── hmi/
        │   ├── hmi.h            # Hmi 抽象接口 + Parent 上报接口
        │   ├── hmi_impl.h/.cpp  # HMI 页面与 WebSocket、蜂鸣器、显示、按钮、开盖
        │   ├── hmi_impl_shell.cpp   # 按钮与开盖终端命令
        │   ├── web_page.h/.cpp  # 内嵌 HMI 页面（/hmi，HTML/CSS/JS）
        ├── spine/
        │   ├── spine.h          # Spine 抽象接口（传感器/执行器）
        │   ├── spine_impl.h/.cpp    # 水位与电机物理仿真、仿真时钟
        │   ├── spine_impl_shell.cpp # sim 终端命令
        │   ├── spine_page.h/.cpp    # 内嵌外设页面（/spine，HTML/CSS/JS）
        │   └── spine_web.cpp        # 外设页面 WebSocket（/spine/ws）与命令处理
        └── brain/
            ├── brain.h              # Brain 抽象接口 + Parent 上报接口
            ├── brain_impl.h/.cpp    # 工作调度、事件总线、动作编排、故障与电源管理
            ├── brain_impl_event.cpp # 外部事件回调（传感器、按键、机盖等）
            ├── brain_impl_sm.cpp    # 主状态机初始化与事件处理
            ├── brain_impl_shell.cpp # dump 终端命令
            ├── brain_context.h      # brain 内部上下文（动作访问模块与事件总线）
            ├── sm_funcs.h           # 状态机判定/动作/事件处理类型定义
            ├── event_id.h/.cpp      # MainState / EventId 定义（含传感器事件）
            ├── event_action.h/.cpp  # 事件动作基类（日志 + 记录 + 事件订阅）
            ├── actions/
            │   ├── step_action.h/.cpp       # 步骤 Action 基类（一次性定时器 + 暂停恢复）
            │   ├── fill_action.*            # 进水（订阅水位事件）
            │   ├── soak_action.*            # 浸泡（开始及每分钟慢速正/反搅动 3 秒）
            │   ├── motor_action.*           # 电机动作（方向/速度/时长，订阅机盖/滚筒事件）
            │   ├── wash_action.*            # 揉洗（RepeatAction 交替正反转 MotorAction）
            │   ├── drain_action.*           # 排水（订阅水位事件）
            │   ├── spin_action.*            # 脱水（使用 MotorAction 快速正转）
            │   └── wash_program_action.*    # 用 SequenceAction 组装完整洗衣程序
            └── ...
```

### 主状态机

`BrainImpl` 内使用 cpp-tbox `tbox::flow::StateMachine` 定义四个主状态：

```
          kStartPressed              kWorkFinished
 kIdle ─────────────────► kWorking ───────────────► kIdle
   │  ▲                     │   ▲
   │  │ kSleepRequested     │   │ kResumePressed
   │  │ (idle timeout/      ▼   │ (fault cleared)
   │  │  power key)       kPaused ──(stop/finish)──► kIdle
   │  ▼
 kSleeping ──(PowerPressed)──► kIdle
```

- `kIdle` → `kWorking`：按下开始，创建并启动 `WashProgramAction`；
- `kWorking` → `kPaused`：按下暂停，`forcePause()`；或步骤 Action 因故障 `block()`；
- `kPaused` → `kWorking`：按下继续，`resume()`；有未解除故障时被 guard 拒绝（04 除外，继续键清除）；
- `kIdle` → `kSleeping`：空闲超时或空闲时按电源键，`Spine::setPowerMode(kSleep)`；
- `kSleeping` → `kIdle`：按电源键，`Spine::setPowerMode(kWork)`。

状态机的 enter/exit/guard 与路由动作集中在 `BrainImpl::initSm()` / `initSmFuncs()` 中。

### Action 工作流程

洗衣流程不再由 brain 手写步骤循环，而是组装为 Action 树：

```
WashProgramAction                     （Composite/流程动作）
└── SequenceAction                    （顺序执行）
    ├── FillAction       进水
    ├── SoakAction       浸泡
    ├── WashAction       揉洗
    │   └── RepeatAction       无限重复
    │       └── SequenceAction
    │           ├── MotorAction  慢速正转
    │           └── MotorAction  慢速反转
    ├── DrainAction      排水
    ├── SpinAction       脱水
    │   └── MotorAction  快速正转
    └── ...
```

- `MotorAction` 接收方向、速度、时长；被停止、暂停或阻塞时立即停止电机；
- `WashAction` 用 `RepeatAction` 交替执行正转/反转 `MotorAction`；
- `SpinAction` 使用 `MotorAction` 驱动快速正转；
- `Spine` 阀门接口统一为 `setInletValve(Valve)` / `setDrainValve(Valve)`，取值为 `Valve::kOpen` / `Valve::kClose`；

- 每个步骤都是独立的 `tbox::flow::EventAction`，运行期间自动订阅 `Brain` 事件总线；
- `Spine` 在水位、滚筒旋转状态变化时通过 `Brain::onWaterLevelChanged()` / `Brain::onDrumRotationChanged()` 上报，
  `Brain` 再发布 `kWaterLevelChanged` / `kDrumRotationChanged` 事件；
  `Hmi` 的机盖状态变化由 `Brain` 发布 `kLidStatusChanged` 事件；
- `FillAction` / `DrainAction` 订阅水位事件判断进排水完成，并用一次性定时器检测水位长时间不变化；
  `MotorAction` 订阅机盖与滚筒旋转事件，并在启动后一次性检查滚筒是否转动；
  不再通过 `onStepTick()` 周期性轮询传感器；
- 故障通过 `block(Reason(故障码))` 上报，`SequenceAction` 会逐级向上阻塞，最终由 Brain 记录；
- 暂停/恢复通过 `forcePause()/resume()` 逐级传递，计时与剩余时长保持不变；
- `WashProgramAction::remainingSecs()` 汇总当前步骤与后续步骤的时长，供 HMI 显示。

### 模块协作

- `App` 实现 `AppContext`，各子模块通过它访问 `config()/database()/hmi()/spine()/brain()/recorder()`，并上报故障；
- `database` 与 `hmi/spine/brain` 同级：其 `settings` 子模块持久化用户个性化设置，HMI 通过 `AppContext::database().settings()` 读写；
- `config` 与 `hmi/spine/brain` 同级：启动时加载 `wash.config` 下的配置，其他模块通过 `AppContext::config()` 读取；
- `Hmi::Parent`：按钮事件与开盖状态变化上报给 `App`，由 `App` 转给 `Brain`；
- 开盖传感器归 `Hmi` 模块所有：`HmiImpl::setLidOpen()` 变化时调用 `on_Hmi_lidStatusChanged()`，
  `App` 转发给 `Brain::onLidStatusChanged()`，Brain 更新主状态机并发布 `kLidStatusChanged` 事件；
- `Brain::Parent`：工作状态、剩余时间、当前动作、完成事件上报给 `App`，由 `App` 转给 `Hmi` 更新显示与蜂鸣器；
- 故障统一经 `AppContext::occurFault()/solveFault()` 提交，`App` 维护故障集合并通知 `Hmi`；
- `Spine` 是被动机构层，在传感器状态变化时通过 `Brain::onWaterLevelChanged()` /
  `Brain::onDrumRotationChanged()` 上报，由 Brain 转换为事件广播；
  各步骤 Action 通过 `BrainContext` 订阅事件完成规则判断与异常检测，Brain 也订阅水位/机盖事件完成故障自动消除；
- 步骤时长与超时使用一次性定时器，由事件驱动开始、暂停、恢复和结束，不再周期性轮询状态。

### 仿真时钟

`spine` 内部维护仿真时钟，每 `sim_tick_ms` 推进 `sim_tick_ms × sim_time_scale` 仿真毫秒。
`brain` 的所有步骤时长、故障阈值均使用仿真时间，因此调整 `sim_time_scale` 可整体加速/减速演示。
这两个参数以及进排水时间、揉洗换向周期等均由 `config` 模块统一加载。

---

## 许可

本项目采用 [MIT License](LICENSE) 开源协议。

Copyright (c) 2026 Hevake Lee <hevake@126.com>