# config 模块

源码：`src/wm/misc/config.h`、`config_impl.h/.cpp`

## 1. 职责

`config` 是 tbox main 树中的配置模块，负责：

1. 向 tbox main 提供配置默认值；
2. 启动时从 `wash.config` 节点读取并校验参数；
3. 把配置以只读结构体 `Config` 暴露给其他模块；
4. 注册 `/wash/config/*` 终端命令，便于运行时查看。

它**不持有任何业务状态**，也不主动通知参数变化。

## 2. 配置数据结构

`Config` 定义在 `misc/config.h`，全部字段及默认值：

| 字段 | 默认值 | 单位 | 说明 | 主要使用者 |
|------|--------|------|------|------------|
| `sim_time_scale` | 60 | 倍 | 1 真实秒 = N 仿真秒 | `SpineImpl` |
| `sim_tick_ms` | 100 | 真实毫秒 | 仿真步进周期 | `SpineImpl`、`BrainImpl` 显示刷新 |
| `fill_level_secs` | 60 | 仿真秒 | 每进一档水所需时间 | `SpineImpl` 水位模型、估算 |
| `drain_full_secs` | 60 | 仿真秒 | 满水位（5 档）排空所需时间 | `SpineImpl` 水位模型、估算 |
| `wash_reverse_secs` | 60 | 仿真秒 | 揉洗时电机单方向运行时长 | `WashAction` |
| `inlet_timeout_secs` | 300 | 仿真秒 | 进水防堵超时 | `FillAction` |
| `drain_timeout_secs` | 60 | 仿真秒 | 排水防堵超时 | `DrainAction` |
| `motor_check_secs` | 2 | 仿真秒 | 电机启动后检查滚筒转动的延时 | `MotorAction` |
| `soak_stir_interval_secs` | 60 | 仿真秒 | 浸泡搅动间隔 | `SoakAction` |
| `soak_stir_duration_secs` | 3 | 仿真秒 | 浸泡时单方向搅动时长 | `SoakAction` |
| `idle_sleep_secs` | 600 | 仿真秒 | 空闲自动休眠超时 | `BrainImpl` |
| `http_bind` | `0.0.0.0:18080` | — | HTTP/WebSocket 监听地址，空串表示关闭网页 | `HttpServiceImpl` |
| `audio_done_file` | `./res/audio/done.wav` | 路径 | 完成提示音文件 | `HmiImpl` |
| `audio_fault_file` | `./res/audio/fault.wav` | 路径 | 故障提示音文件 | `HmiImpl` |

> `Config` 中**没有** recorder/database 的路径，它们分别属于 `recorder` 模块与 `database.settings` 子模块自己的配置节点。

## 3. 加载与校验

`ConfigImpl` 生命周期：

1. `onFillDefaultConfig()`：把 `Config` 的默认值写入 tbox main 的配置 JSON；
2. 用户配置通过 `merge_patch` 合并，因此“用户未填写”的字段最终会是默认值；
3. `onInit()`：
   - 用 `tbox::util::json::GetField()` 读取每个字段；
   - 对时间类参数做下限校验：`sim_time_scale`、`sim_tick_ms`（20~5000）、各 `*_secs` 均不得小于 1；
   - 注册 `/wash/config` 终端节点。

### 旧配置键兼容

历史版本使用 `hmi_http_bind`。由于默认配置会先合并 `http_bind`，简单判断“是否存在旧键”并不可靠。实现方式：

```cpp
std::string legacy_http_bind;
const bool has_legacy = GetField(js, "hmi_http_bind", legacy_http_bind);
GetField(js, "http_bind", config_.http_bind);
if (has_legacy && config_.http_bind == Config().http_bind)
  config_.http_bind = legacy_http_bind;
```

即：**当 `http_bind` 仍为默认值且存在旧键时，优先采用旧键**。新配置建议只写 `http_bind`。

## 4. 其他模块如何读取

- `spine` 在 `onInit` 中一次性读取仿真参数并缓存（`time_scale_`、`tick_ms_`、进排水时长）；
- `brain` 在工作流程中按需读取（如 `idle_sleep_secs`、`http_bind` 仅用于日志）；
- 所有动作通过 `BrainContext::config()` 直接读取，不再经过 `WashParams` 之类的中间结构；
- 运行时通过 `/wash/config/<field>` 修改的值只影响之后读取该字段的逻辑；已经创建的定时器/动作不会自动重建，通常建议修改配置后重启程序。

## 5. 终端接口

| 命令 | 说明 |
|------|------|
| `/wash/config/dump` | 以 JSON 输出当前生效配置 |
| `/wash/config/sim_time_scale` | 查看/设置仿真倍速 |
| `/wash/config/fill_level_secs` | 查看/设置进一档水时长 |
| ... | 每个 `Config` 字段都会由 `ADD_FUNC` 自动挂载同名节点 |

节点支持查看与赋值，具体语法由 tbox terminal 提供；赋值后不会触发持久化，重启即恢复配置文件内容。

## 6. 配置示例

完整示例见 [configuration.md](../configuration.md)。最小可运行配置需要 tbox main 的日志、`telnetd` 以及 `wash.config` 节点，其余模块节点可省略。