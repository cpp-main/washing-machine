# washing_machine 文档

本目录是洗衣机模拟程序的完整技术文档。README 只保留用途与快速上手，本文档面向需要理解、修改或扩展代码的读者。

## 阅读路线

建议按以下顺序阅读：

1. [总体架构](architecture.md) —— 先建立模块、生命周期与数据流的整体认识；
2. [config](modules/config.md) —— 了解所有可调参数；
3. [spine](modules/spine.md) —— 理解“物理世界”如何被模拟；
4. [brain](modules/brain.md) —— 主状态机、事件总线、EventAction 与洗衣流程；
5. [hmi](modules/hmi.md)、[http](modules/http.md) —— 人机交互与网页服务；
6. [database](modules/database.md)、[recorder](modules/recorder.md) —— 持久化与操作记录；
7. [Web 接口](web-api.md)、[终端命令](terminal-commands.md)、[配置参考](configuration.md)、[洗衣程序与故障](wash-programs.md)、[代码结构](code-structure.md) —— 按需查阅。

## 文档索引

| 文档 | 内容 |
|------|------|
| [architecture.md](architecture.md) | 框架、`App/AppContext/Parent`、模块装配、启动/停止顺序、事件与数据流 |
| [modules/config.md](modules/config.md) | 配置模块：字段、校验、旧键兼容、终端访问 |
| [modules/http.md](modules/http.md) | App 级 HTTP 服务：服务器、中间件链、页面注册、失败策略 |
| [modules/hmi.md](modules/hmi.md) | HMI：面板状态、按钮、显示/指示灯、蜂鸣器、个性化、WebSocket |
| [modules/spine.md](modules/spine.md) | 执行与感知机构：仿真时钟、水位/电机模型、模拟故障、传感器上报、外设页 |
| [modules/brain.md](modules/brain.md) | 大脑：主状态机、事件总线、BrainContext、EventAction、动作树、故障与电源 |
| [modules/database.md](modules/database.md) | 个性化设置持久化：加载、校验、防抖异步写入 |
| [modules/recorder.md](modules/recorder.md) | 操作记录：级别、异步写入、落盘方式 |
| [web-api.md](web-api.md) | 页面地址、HMI/外设 WebSocket 消息协议 |
| [terminal-commands.md](terminal-commands.md) | 所有终端命令与示例 |
| [configuration.md](configuration.md) | `config/default.conf` 完整参考与仿真倍速说明 |
| [wash-programs.md](wash-programs.md) | 正常洗/快洗/脱水流程、浸泡搅动、故障码与演示步骤 |
| [code-structure.md](code-structure.md) | 源码目录、构建方式、新增文件注意事项 |

## 约定

- **时间**：除特别说明外，配置与业务中的时长均以“仿真秒”为单位。真实等待时间 = 仿真时间 / `sim_time_scale`。
- **标识**：代码、日志（`[...]` 内）与持久化数据使用英文标识（如 `Working`、`InletBlocked`）；网页与 `recorder` 的中文文案由 `common/display_name.*` 负责映射。
- **事件**：`EventId` 同时用于主状态机与 brain 内部事件总线，定义在 `brain/event_id.h`。
- **故障**：故障码定义在 `common/fault_code.h`；01~04 的触发与消除见 [wash-programs.md](wash-programs.md)。