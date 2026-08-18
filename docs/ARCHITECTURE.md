# OilWatch Architecture

当前代码规模：约 1930 行业务源码，不包含 Qt 自动生成的 moc、目标文件和构建产物。项目不以代码行数作为质量指标，新增功能必须先确定边界、接口和测试入口。

## Module Boundaries

### Frontend

`MainWindow` 只负责页面、用户动作和展示状态。它不解析 Modbus、不直接执行 SQL、不拥有采集线程。

`MonitoringService` 是前后端边界。它向前端暴露启动、停止、连接、历史查询等稳定命令和数据/错误信号；线程、worker 和数据库连接都封装在 service 内。

### Application / Backend

`DeviceWorker` 负责采集生命周期、TCP 缓冲和断线重连；`StorageWorker` 负责异步持久化；`Logger` 负责统一日志出口。跨层通信只使用 Qt signal/slot 或明确的 service API。

### Domain

`DeviceSample` 是采集数据契约。油井、管线和 DCS 使用同一个采样结构，场景差异通过 `scene` 和设备字段表达，避免 UI 直接依赖驱动内部对象。

`RuleEngine` 是纯业务规则组件，不依赖 Qt 窗口、TCP 或数据库。输入采样，输出报警结果，便于单元测试和替换规则。

`DeviceStateMachine` 统一描述设备从启动、采集、连接、故障、重连到停止的生命周期；`StorageWorker` 在自己的线程中聚合样本并使用事务批量写入，关闭前由 service 强制 flush。

### Extension

`IProtocolPlugin` 是协议扩展入口，`PluginManager` 负责内置插件注册和外部动态插件加载。Modbus TCP 当前是第一个协议插件。后续设备接入、报警规则和存储后端应沿用独立接口，不允许直接修改主窗口。

`IDeviceDriver` 是设备采集扩展入口，当前内置 `SimulatedOilDriver`；`IStorageBackend` 是存储扩展入口，当前由 SQLite `DatabaseManager` 实现。worker 只依赖这些接口，不直接决定具体设备或数据库方案。

`ConfigManager` 管理 JSON 配置和热更新；配置变化通过信号通知应用层，不让配置文件访问扩散到各个模块。

`DiagnosticsServer` 只提供本机诊断查询：`GET /health` 返回服务健康状态，其他查询返回最新遥测快照。它不直接访问数据库和 UI，避免诊断功能反向耦合页面。

## Lifecycle

1. 主窗口创建并装配 backend。
2. 采集线程和存储线程启动。
3. 存储线程创建自己的 SQLite connection。
4. 设备 worker 进入模拟或 TCP 状态。
5. 样本通过 queued signal 进入 UI 和 storage queue。
6. 窗口关闭时先停止采集，再退出线程，最后释放插件和数据库连接。

## Error Policy

- 协议错误：丢弃当前帧、记录错误和上下文，不让异常数据进入数据库。
- 连接错误：更新连接状态，记录原因，按固定间隔重连。
- 存储错误：发出 storageFault，保留界面运行状态，禁止静默失败。
- 权限错误：拒绝命令，同时写入审计日志。
- UI 不捕获底层异常细节，只展示稳定的错误消息。

## Test Seams

- `ModbusCodec` 可以用纯函数测试请求帧、响应帧、长度错误和事务 ID 错误。
- `IProtocolPlugin` 可以用假的协议插件测试 worker，而不连接真实 PLC。
- `StorageWorker` 可以使用临时 SQLite 文件验证写入和查询。
- `MainWindow` 只需要验证 signal 到 UI 状态的映射，不需要测试 TCP 细节。
- `tests/tests.pro` 提供独立 QTest 入口，当前覆盖 Modbus 往返帧、事务 ID 错误和管线泄漏规则。

## Complexity Rules

- 一个模块用一句话描述职责；超过一句话先拆职责。
- 依赖接口，不依赖具体实现。
- 优先组合和明确的 service API，非必要不通过继承扩展。
- 不新增全局可变状态。
- 每次只增加一个可验证的垂直切片：接口、实现、测试、界面接入一起完成。
