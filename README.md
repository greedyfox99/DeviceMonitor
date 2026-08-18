# OilWatch - 石油生产设备监控上位机

OilWatch 是一个基于 Qt 6 / C++17 的石油行业设备监控客户端，面向油田采集站、输油管道和炼油厂 DCS 控制室场景。项目提供设备采集、Modbus TCP 协议、实时趋势、报警规则、异步存储、诊断接口和可扩展插件边界。

项目默认使用内置油田模拟驱动，因此不依赖真实 PLC 即可运行和演示完整数据链路。接入现场设备时，需要根据厂商寄存器表、通信参数和安全规范实现对应驱动。

本项目采用“界面、应用服务、领域逻辑、基础设施、扩展插件”分层组织代码。README 先说明如何运行项目，再说明各模块的职责和扩展方式；具体设计决策记录在 `docs/` 中，便于开发、评审和后续维护。

---

## 功能概览

| 分类 | 当前能力 |
| --- | --- |
| 场景 | 油井远程监控、输油管道监测、炼油厂 DCS 控制室 |
| 设备数据 | 电流、电压、井口压力、温度、冲程、流量、液位、阀门状态 |
| 通信 | Modbus TCP MBAP 帧、03 功能码、TCP 半包缓存、异常重连 |
| 采集 | 独立采集线程、设备状态机、内置油田模拟驱动 |
| 报警 | 管线泄漏、井口超压、反应釜超温、流量突变规则 |
| 存储 | SQLite、独立存储线程、事务批量写入、schema version |
| 配置 | JSON 默认配置、配置热更新、设备端点和角色配置 |
| 诊断 | 本机 HTTP 健康检查与最新遥测查询 |
| 扩展 | 协议插件接口、设备驱动接口、存储后端接口 |
| 质量 | QTest 覆盖 Modbus 帧和基础报警规则 |

---

## 项目结构

```text
OilWatch/
├── DeviceMonitor.pro              # 唯一 qmake 工程入口
├── src/
│   ├── app/                       # UI 组装和主窗口
│   ├── ui/                        # 自定义趋势图控件
│   ├── domain/                    # 采样、报警、规则、状态机
│   ├── application/               # MonitoringService、诊断 HTTP 服务
│   ├── infrastructure/
│   │   ├── config/                # JSON 配置和热更新
│   │   ├── logging/               # 文件与 UI 日志出口
│   │   ├── storage/               # SQLite、存储线程、批量事务
│   │   └── transport/             # TCP、Modbus、采集 worker
│   └── plugins/
│       ├── protocol/              # 协议插件接口和 Modbus TCP 插件
│       ├── device/                # 设备驱动接口和模拟油田驱动
│       └── storage/               # 存储后端接口
├── tests/                         # QTest 核心测试工程
├── docs/                          # 架构和模块说明
├── GIT_PRACTICE.md                # Git 提交、分支和恢复练习
└── run_oilwatch.bat               # Windows 启动脚本
```

---

## 架构

```text
Qt Widgets UI
      |
MonitoringService
      |
  +---+-----------------------+
  |                           |
DeviceWorker              StorageWorker
  |                           |
Protocol / Driver         IStorageBackend
Plugins                   SQLite
  |
RuleEngine -> Alert / DiagnosticsServer
```

### 模块职责

- `MainWindow`：页面展示和用户操作，不直接解析协议或执行 SQL。
- `MonitoringService`：应用层门面，负责 worker 生命周期和 UI/backend 信号边界。
- `DeviceWorker`：设备状态机、TCP 缓冲、重连和采集调度入口。
- `RuleEngine`：纯规则组件，输入采样，输出报警结果。
- `StorageWorker`：在独立线程聚合数据，每 500ms 或 20 条样本触发一次 SQLite 事务提交。
- `DiagnosticsServer`：仅提供本机诊断查询，不直接依赖 UI 和数据库实现。

详细设计见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

### 设计约束

- UI 只负责展示状态和转发用户操作，不直接访问设备、协议解析器或数据库。
- 应用层通过明确接口协调采集、报警、存储和诊断，统一管理启动、停止和故障恢复。
- 领域规则尽量保持为无 UI、无数据库依赖的纯组件，便于单元测试和复用。
- 设备、协议和存储通过接口接入；新增实现不应改变已有模块的核心职责。
- 跨线程通信使用 Qt 信号槽和明确的数据对象，避免共享可变全局状态。

---

## 环境要求

| 项目 | 要求 |
| --- | --- |
| 操作系统 | Windows 10/11 64-bit |
| Qt | Qt 6.11.1 MinGW 64-bit |
| 编译器 | Qt bundled MinGW 13.1.0 64-bit |
| 构建系统 | qmake + jom / Qt Creator |
| 标准 | C++17 |

> 请使用 `Qt 6.11.1 MinGW 64-bit` Kit。不要将 Qt 6 MinGW 库与系统安装的其他 MinGW 混用，否则链接阶段可能出现 `__imp___argc` 错误。

---

## 构建与运行

### Qt Creator

1. 打开 `DeviceMonitor.pro`。
2. 选择 `Qt 6.11.1 MinGW 64-bit` Kit。
3. 执行 **Build -> Run qmake**。
4. 执行 **Build Project** 或按 `Ctrl+B`。
5. 按 `Ctrl+R` 运行。

应用启动后会自动开始模拟采集。运行时数据会生成在：

```text
debug/device_monitor.db
debug/config/oilwatch.json
debug/logs/device-monitor.log
```

### 命令行

建议从 Qt 6.11.1 MinGW 命令行执行：

```batch
qmake DeviceMonitor.pro
jom
debug\OilWatchMonitor.exe
```

也可以使用 [run_oilwatch.bat](run_oilwatch.bat) 启动已构建的 Debug 程序。

---

## 诊断接口

应用运行后会监听本机 `127.0.0.1:9090`。

```text
GET /health       服务健康状态
GET /telemetry    最新设备遥测快照
```

示例：

```powershell
Invoke-WebRequest http://127.0.0.1:9090/health
Invoke-WebRequest http://127.0.0.1:9090/telemetry
```

---

## 测试

核心测试独立于 UI，覆盖 Modbus 编解码和报警规则：

```batch
cd tests
qmake tests.pro
jom
release\OilWatchCoreTests.exe
```

当前测试用例：

- Modbus TCP 读寄存器响应往返解析
- Modbus 事务 ID 不匹配
- 管线泄漏报警规则

---

## 配置与扩展

`debug/config/oilwatch.json` 会在首次运行时生成。可配置 Modbus 地址、端口、采样周期和报警阈值；应用会监听文件变化并重新加载。

扩展时优先依赖接口：

- 新协议：实现 `IProtocolPlugin`。
- 新设备：实现 `IDeviceDriver`。
- 新存储后端：实现 `IStorageBackend`。

不要在 `MainWindow` 中直接增加协议解析、设备轮询或数据库 SQL。

---

## 开发与 Git 工作流

项目已配置 `.gitignore`，不会提交构建产物、SQLite 数据库、日志和 Qt Creator 个人配置。

```powershell
git status
git add .
git commit -m "chore: create OilWatch baseline"
git switch -c feat/modbus-device-driver
```

提交前应先完成构建和测试，并通过 `git diff --check` 检查空白字符。分支、提交、回滚和冲突处理约定见 [GIT_PRACTICE.md](GIT_PRACTICE.md)。

---

## 说明

OilWatch 当前使用内置模拟设备和标准 Modbus TCP 帧处理流程验证架构与功能。仓库明确区分“可运行的系统能力”和“现场设备适配工作”：项目不声明已部署到真实油田生产环境；接入真实设备前应完成寄存器映射、单位换算、超时重试、现场联调、安全联锁和测试验证。
