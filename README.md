# washing_machine

[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

基于 [cpp-tbox](https://github.com/cpp-main/cpp-tbox) 框架实现的**洗衣机行为仿真程序**。

程序用软件模拟洗衣机的执行机构、传感器、人机面板与洗衣流程，不连接真实硬件。适合用于：

- 演示状态机 + 事件驱动动作树的业务编排；
- 验证洗衣流程、故障检测与自动恢复；
- 学习 `App + AppContext + SubModule + Parent` 的模块化工程结构。

## 功能

- 七个同级子模块：`config`、`http`、`hmi`、`spine`、`brain`、`database`、`recorder`；
- 主状态机：空闲中 / 工作中 / 暂停中 / 休眠中；
- 正常洗、快洗、脱水三种程序，由 `SequenceAction` + `EventAction` 组装；
- 水位/滚筒传感器事件驱动动作完成与异常检测，无周期性轮询；
- 进水堵塞、排水堵塞、开盖、电机故障四类故障，支持自动消除或按键清除；
- 工作模式 / 休眠模式，空闲自动休眠；
- 网页：主页、HMI 控制面板、外设调试页面，均带 WebSocket 实时状态；
- 终端：按钮、机盖、传感器与故障模拟、dump、Graphviz 状态图；
- 个性化设置持久化、操作记录异步落盘。

## 快速开始

### 依赖

已构建安装的 [cpp-tbox](https://github.com/cpp-main/cpp-tbox)，默认位于 `$HOME/.tbox`。

### 构建

```bash
cd src
make
```

生成 `src/washing_machine`。

### 运行

```bash
# 在工程根目录执行（需要读取 res/audio）
./run.sh
# 或
./src/washing_machine -c ./config/default.conf
```

启动后：

- 默认处于**休眠模式**，先按一次电源键唤醒；
- 网页主页：<http://127.0.0.1:18080/>；
  - HMI 控制面板：<http://127.0.0.1:18080/hmi>
  - 外设页面：<http://127.0.0.1:18080/spine>
- 终端：`telnet 127.0.0.1 20000`。

默认 60 倍速仿真（1 真实秒 = 1 仿真分钟），正常洗约 45 秒、快洗约 15 秒完成。

```bash
# 从默认休眠唤醒并开始一次洗衣
printf '/wash/hmi/press_power\r\n' | nc 127.0.0.1 20000
printf '/wash/hmi/press_start_pause\r\n' | nc 127.0.0.1 20000
```

## 文档

完整技术文档位于 [`docs/`](docs/README.md)：

| 文档 | 内容 |
|------|------|
| [总体架构](docs/architecture.md) | 框架、模块装配、生命周期、事件与数据流 |
| [brain 模块](docs/modules/brain.md) | 主状态机、事件总线、EventAction、动作树、故障与电源 |
| [spine 模块](docs/modules/spine.md) | 仿真时钟、水位/电机模型、传感器上报、外设页 |
| [hmi 模块](docs/modules/hmi.md) | 面板状态、按钮、显示、蜂鸣器、WebSocket |
| [http 模块](docs/modules/http.md) | App 级 HTTP 服务与页面/WS 注册 |
| [config 模块](docs/modules/config.md) | 配置字段与加载校验 |
| [database 模块](docs/modules/database.md) | 个性化设置持久化 |
| [recorder 模块](docs/modules/recorder.md) | 操作记录格式与异步写入 |
| [Web 接口](docs/web-api.md) | 页面地址与两个 WebSocket 协议 |
| [终端命令](docs/terminal-commands.md) | 全部命令速查 |
| [配置参考](docs/configuration.md) | `config/default.conf` 详解 |
| [洗衣程序与故障](docs/wash-programs.md) | 三种程序流程、故障码与演示步骤 |
| [代码结构](docs/code-structure.md) | 目录、构建、扩展方式 |

## 许可

本项目采用 [MIT License](LICENSE)。

Copyright (c) 2026 Hevake Lee <hevake@126.com>