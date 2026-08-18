# OilWatch 石油生产设备监控上位机

这是一个可以直接运行的 Qt Widgets 演示项目，用模拟设备替代真实 PLC，演示石油行业上位机的完整数据链路：设备采集、线程解耦、实时监控、报警、趋势、SQLite 存储和运行日志。

## 当前演示场景

1. 油井远程监控：抽油机电流、电压、井口压力、温度、冲程次数和产液流量。
2. 输油管道监测：实时压力、流量、温度、差压、泄漏预警和趋势图。
3. 炼油厂 DCS 控制室：反应釜温度、储罐液位、阀门状态和控制命令演示。

## 代码边界

- `DeviceWorker`：采集线程；当前提供模拟采集和按行 JSON 的 TCP 接收入口。
- `ModbusCodec`：Modbus TCP MBAP 头、03 功能码读保持寄存器请求/响应编解码和长度校验。
- TCP 连接：支持连接成功后主动读寄存器、部分 TCP 帧缓存、连接断开后 3 秒重连。
- `RuleEngine`：统一处理管线泄漏、井口超压、反应釜超温和流量突变规则。
- `ConfigManager`：JSON 配置、默认配置生成和文件热更新。
- `tests/tests.pro`：独立 QTest，覆盖协议帧和规则引擎。
- `DiagnosticsServer`：本机 `9090` 端口提供 `/health` 和最新遥测 JSON 查询。
- `IDeviceDriver` / `SimulatedOilDriver`：设备驱动扩展入口和内置油田模拟驱动。
- `IStorageBackend`：存储后端扩展入口，当前由 SQLite 实现。
- `StorageWorker`：存储线程；每个线程使用自己的 SQLite 连接。
- `DatabaseManager`：油田采样表和历史查询。
- `Logger`：界面日志和文件日志。
- `TrendChart`：不依赖 Qt Charts 的轻量趋势图控件。
- `MainWindow`：只负责界面展示、用户操作和信号连接。
- 管线和 DCS 场景与油井场景共用采集、报警、日志和 SQLite 存储链路，不是静态说明页。
- 设备配置：保存 Modbus TCP 地址、端口和当前角色；管理员可以执行阀门控制，操作员控制会被拒绝并记录审计日志。

## 运行

使用 Qt Creator 打开 `DeviceMonitor.pro`，选择 Qt 6.11.1 MinGW 64-bit Kit，构建并运行。程序启动后会自动启动模拟采集，也可以点击按钮停止或重新启动。

命令行构建时必须统一 qmake、gcc、g++ 的工具链。推荐使用 Qt 自带的：

```text
C:\Qt\6.11.1\mingw_64\bin\qmake.exe
C:\Qt\Tools\mingw1310_64\bin\g++.exe
```

## 面试表述

建议说：“这是一个面向油田采集站的个人练习项目，使用 Qt/C++ 搭建设备监控链路。当前用模拟器验证采集和异常流程，通信层预留 TCP/Modbus 接入位置，不能把它描述成真实生产现场项目。”

真实接入设备前还需要根据厂家协议补充寄存器表、数据缩放、CRC、超时、重试、断线重连和现场联调测试。
