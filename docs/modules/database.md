# database 模块

源码：`src/wm/database/database.h`、`database_impl.h/.cpp`、`settings.h`、`settings_impl.h/.cpp`

## 1. 结构

```text
database (DatabaseImpl)
└── settings (SettingsImpl)
```

- `DatabaseImpl`：数据库模块的门面，负责挂载 `settings` 子模块，并提供 `AppContext::database()`；
- `SettingsImpl`：真正持久化用户设置的子模块。

当前只有“个性化洗衣偏好”一类设置，但结构上预留了继续增加其它设置项（语言、服务器、时区等）的空间。

## 2. 个性化设置的数据

```cpp
struct WashPreference {
  int water_level;   // 1~5
  WashMode mode;     // Normal / Quick / Spin
};
```

接口：

```cpp
bool getWashPreference(WashPreference&) const;  // 无保存数据时返回 false
bool saveWashPreference(const WashPreference&); // 校验并异步落盘
bool hasWashPreference() const;
```

HMI 在 `savePersonalization()` / `usePersonalization()` 中调用它们。

## 3. 文件格式

默认文件：`/tmp/washing_machine/settings.json`（由 `wash.database.settings.filename` 配置）。

```json
{
  "personalization": {
    "water_level": 3,
    "mode": "Quick"
  }
}
```

- `mode` 使用英文标识（`Normal/Quick/Spin`），由 `StringToWashMode()` 解析；
- 文件不存在、JSON 解析失败、缺少 `personalization`、字段非法或水位越界，都视为“未保存”，不会阻止程序启动；
- 初始化时还会创建文件所在目录。

## 4. 启动加载

`SettingsImpl::onInit()`：

1. 读取 `filename`；
2. 若路径非空，确保父目录存在；
3. 初始化 10ms 防抖定时器；
4. `loadFromFile()`：
   - 读取 JSON；
   - 读取 `personalization.water_level`、`personalization.mode`；
   - 校验水位 1~5、模式字符串合法；
   - 成功则设置 `has_wash_preference_ = true`；
5. 注册 `/wash/database/settings` dump 节点。

## 5. 保存流程（内存 + 防抖 + 异步落盘）

`saveWashPreference()`：

1. 校验水位 1~5；
2. 立即更新内存中的 `wash_preference_` 与 `has_wash_preference_`；
3. 调用 `syncToFileLater()`：
   - 禁用并重新启用 10ms 一次性定时器；
   - 短时间内多次保存只会触发一次落盘（防抖合并）；
4. 返回成功。

定时器到期 `syncToFile()`：

1. 构造 JSON（只包含 `personalization` 节点）；
2. 把“文件名 + 内容”投递到 tbox 线程池；
3. 线程池中调用 `WriteStringToFileSafety(filepath, content, true)`。

### WriteStringToFileSafety

`common/util.cpp` 中的安全写法：

1. 加进程内互斥锁，避免并发写同一文件；
2. 写入 `filepath + ".tmp"`；
3. `sync_now = true`（同步落盘）；
4. 原子 `rename(tmp, filepath)`；
5. 失败重试 3 次，每次间隔 100ms；
6. 全部失败只记录警告，不影响主流程。

因此即使写入过程中断电，也不会留下半截的正式文件。

## 6. 线程模型

- 内存更新与防抖定时器在事件循环线程；
- 实际文件写入在线程池，不阻塞事件循环；
- 读取只在 `onInit` 阶段发生。

## 7. 诊断

| 命令 | 说明 |
|------|------|
| `/wash/database/dump` | 输出 `has_settings` |
| `/wash/database/settings/dump` | 输出文件名、是否有保存数据、`personalization` 内容 |

日志前缀 `[DB][SETTINGS]`。