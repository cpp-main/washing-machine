# recorder 模块

源码：`src/wm/misc/recorder.h`、`recorder_impl.h/.cpp`

## 1. 职责

`recorder` 负责把洗衣机关键操作按级别异步写入独立文件，方便排查与演示。它与 tbox 的日志系统相互独立：

- tbox 日志：开发调试信息，输出到 stdout/日志文件，可按模块过滤级别；
- recorder：面向“用户/业务操作”的记录，内容为中文，带级别与时间戳。

## 2. 接口

```cpp
class Recorder {
 public:
  virtual void error(const std::string&) = 0;
  virtual void warn(const std::string&) = 0;
  virtual void important(const std::string&) = 0;
  virtual void info(const std::string&) = 0;
  virtual void debug(const std::string&) = 0;
};
```

各模块通过 `AppContext::recorder()` 使用。

## 3. 级别与格式

| 方法 | 前缀字符 | 颜色码 | 含义 |
|------|----------|--------|------|
| `error` | `E` | 91 | 错误 |
| `warn` | `W` | 93 | 警告 |
| `important` | `I` | 95 | 重要操作（开始/完成/故障/电源等） |
| `info` | `I` | 32 | 一般信息（按钮、阀门、电机、水位等） |
| `debug` | `D` | 36 | 细节（每个动作的开始/成功/暂停/恢复等） |

写出的行格式：

```text
<ANSI 颜色><级别> YYYY-MM-DD HH:MM:SS.uuuuuu <内容><ANSI 复位>\n
```

时间戳在调用 `write()` 时通过 `gettimeofday()` 获取，因此异步写入顺序不会影响时间准确性。

## 4. 异步写入

- `RecorderImpl` 持有一个 `tbox::eventx::WorkThread`（基于事件循环的工作线程）；
- 每次记录把 `{时间戳, 级别, 文件名, 内容}` 投递到工作线程；
- 工作线程逐个调用 `WriteRecord()`：
  - 自动创建父目录；
  - 以 `O_CREAT | O_WRONLY | O_APPEND | O_DSYNC` 打开文件（每次写都打开/关闭）；
  - `O_DSYNC` 保证内容写入磁盘后才返回，避免断电丢失；
  - 权限 `0600`。

> 因为每次都是独立打开/追加/关闭，即使进程异常退出，已成功返回的记录也不会丢失。

## 5. 配置与开关

配置节点：`wash.recorder.filename`，默认 `/tmp/washing_machine/wash_record.log`。

- 路径为空：`is_enabled_ = false`，所有记录直接丢弃；
- 路径非空：启动时打印 `[RECORDER] Operation record file: ...`。

模块没有终端命令；运行中不能切换文件，修改配置后需重启。

## 6. 清理

`onCleanup()` 调用 `worker_.cleanup()`，确保工作线程在模块销毁前停止，避免写入已释放的资源。

## 7. 典型记录内容

- 程序启动/退出；
- 主状态机切换（中文状态名）；
- 用户暂停/继续/停止、开始某模式、水位/模式选择；
- 故障发生/消除、故障码与中文名；
- 电机启停与方向、阀门开关、水位检测、机盖开合；
- 每个 Step Action 的开始、成功、阻塞、暂停、恢复；
- 蜂鸣器提示音。

示例：

```text
I 2026-11-17 21:09:10.140530 [脱水动作] 成功
I 2026-11-17 21:09:10.140736 洗衣程序完成
```