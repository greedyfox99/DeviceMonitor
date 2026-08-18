#include "mainwindow.h"

#include "databasemanager.h"
#include "logger.h"
#include "monitoringservice.h"
#include "trendchart.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 第一步先创建界面，后面才能连接按钮和定时器信号。
    buildUi();

    Logger::instance().initialize(QCoreApplication::applicationDirPath() + "/logs/device-monitor.log");
    connect(&Logger::instance(), &Logger::messageReady,
            this, &MainWindow::appendLog, Qt::QueuedConnection);

    service = new MonitoringService(this);
    connect(service, &MonitoringService::sampleReady,
            this, &MainWindow::onSampleReady, Qt::QueuedConnection);
    connect(service, &MonitoringService::connectionChanged,
            this, &MainWindow::updateConnectionState, Qt::QueuedConnection);
    connect(service, &MonitoringService::fault,
            this, &MainWindow::onDeviceFault, Qt::QueuedConnection);
    connect(service, &MonitoringService::alertRaised, this,
            [this](const Alert &alert) { onDeviceFault(alert.message); }, Qt::QueuedConnection);
    connect(service, &MonitoringService::healthChanged, this,
            [this](const QString &message) { appendLog(message); }, Qt::QueuedConnection);
    connect(service, &MonitoringService::deviceStateChanged, this,
            [this](const QString &state) { appendLog("设备状态：" + state); }, Qt::QueuedConnection);
    connect(service, &MonitoringService::storageOpened,
            this, &MainWindow::onStorageOpened, Qt::QueuedConnection);
    connect(service, &MonitoringService::historyReady,
            this, &MainWindow::showHistoryRows, Qt::QueuedConnection);

    // 按钮点击后调用 toggleSimulation()。
    connect(simulationButton, &QPushButton::clicked,
            this, &MainWindow::toggleSimulation);
    connect(historyButton, &QPushButton::clicked,
            this, &MainWindow::showHistory);
    connect(settingsButton, &QPushButton::clicked,
            this, &MainWindow::openSettings);
    connect(tcpButton, &QPushButton::clicked,
            this, &MainWindow::connectModbusEndpoint);

    // QSettings 负责从本地恢复上次保存的窗口状态。
    QSettings settings("MarkMindStudy", "DeviceMonitor");
    modbusHost = settings.value("modbus/host", modbusHost).toString();
    modbusPort = quint16(settings.value("modbus/port", modbusPort).toUInt());
    operatorRole = settings.value("security/role", operatorRole).toString();
    restoreGeometry(settings.value("windowGeometry").toByteArray());
    APP_LOG_INFO("程序启动，当前使用模拟设备数据");
    QTimer::singleShot(500, this, [this] {
        if (!simulationRunning)
            toggleSimulation();
    });
}

void MainWindow::buildUi()
{
    setWindowTitle("OilWatch 石油生产设备监控上位机");
    resize(1180, 760);

    auto *centralWidget = new QWidget(this);
    auto *layout = new QVBoxLayout(centralWidget);

    auto *topLayout = new QHBoxLayout;
    auto *title = new QLabel("OilWatch  ·  油田采集站监控中心", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #e2e8f0;");
    simulationButton = new QPushButton("启动模拟采集", this);
    historyButton = new QPushButton("历史数据", this);
    settingsButton = new QPushButton("设备配置", this);
    tcpButton = new QPushButton("连接 Modbus", this);
    connectionLabel = new QLabel("● 采集线程未启动", this);
    connectionLabel->setStyleSheet("color: #f59e0b; font-weight: bold;");
    topLayout->addWidget(title);
    topLayout->addStretch();
    topLayout->addWidget(simulationButton);
    topLayout->addWidget(historyButton);
    topLayout->addWidget(settingsButton);
    topLayout->addWidget(tcpButton);
    topLayout->addWidget(connectionLabel);

    auto *dashboard = new QWidget(this);
    auto *dashboardLayout = new QVBoxLayout(dashboard);
    auto *metrics = new QGridLayout;
    auto metric = [this](const QString &name, QLabel **value, const QString &color) {
        auto *box = new QGroupBox(name, this);
        auto *boxLayout = new QVBoxLayout(box);
        *value = new QLabel("--", box);
        (*value)->setStyleSheet("font-size: 24px; font-weight: bold; color: " + color + ";");
        boxLayout->addWidget(*value);
        return box;
    };
    metrics->addWidget(metric("井口压力 / MPa", &pressureValue, "#38bdf8"), 0, 0);
    metrics->addWidget(metric("站场流量 / m³/h", &flowValue, "#34d399"), 0, 1);
    metrics->addWidget(metric("储罐液位 / %", &levelValue, "#fbbf24"), 0, 2);
    metrics->addWidget(metric("活动报警 / 条", &alarmValue, "#fb7185"), 0, 3);

    deviceTable = new QTableWidget(3, 8, this);
    deviceTable->setHorizontalHeaderLabels({"设备", "电流 A", "电压 V", "井口压力 MPa", "温度 C", "冲程/min", "流量 m³/h", "状态"});
    deviceTable->horizontalHeader()->setStretchLastSection(true);
    deviceTable->verticalHeader()->setVisible(false);
    deviceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    const QStringList devices = {"抽油机-01", "抽油机-02", "抽油机-03"};
    for (int row = 0; row < devices.size(); ++row) {
        deviceTable->setItem(row, 0, new QTableWidgetItem(devices[row]));
        for (int column = 1; column < deviceTable->columnCount(); ++column)
            deviceTable->setItem(row, column, new QTableWidgetItem("--"));
    }

    pressureChart = new TrendChart("井口压力趋势", "MPa", this);
    flowChart = new TrendChart("输油流量趋势", "m³/h", this);
    auto *charts = new QHBoxLayout;
    charts->addWidget(pressureChart);
    charts->addWidget(flowChart);

    alarmList = new QListWidget(this);
    alarmList->setMaximumHeight(105);
    alarmList->addItem("暂无报警");
    alarmValue->setText("0");
    logEdit = new QTextEdit(this);
    logEdit->setReadOnly(true);
    logEdit->setMaximumHeight(105);
    logEdit->setPlaceholderText("系统运行日志");

    layout->addLayout(topLayout);
    dashboardLayout->addLayout(metrics);
    dashboardLayout->addWidget(new QLabel("油井远程监控 / 抽油机实时采集", this));
    dashboardLayout->addWidget(deviceTable);
    dashboardLayout->addLayout(charts);
    auto *bottom = new QHBoxLayout;
    auto *alarmsBox = new QGroupBox("报警中心", this);
    auto *alarmsLayout = new QVBoxLayout(alarmsBox);
    alarmsLayout->addWidget(alarmList);
    auto *logsBox = new QGroupBox("运行日志", this);
    auto *logsLayout = new QVBoxLayout(logsBox);
    logsLayout->addWidget(logEdit);
    bottom->addWidget(alarmsBox);
    bottom->addWidget(logsBox);
    dashboardLayout->addLayout(bottom);

    auto *tabs = new QTabWidget(this);
    tabs->addTab(dashboard, "油井远程监控");
    auto *pipeline = new QWidget(this);
    auto *pipelineLayout = new QVBoxLayout(pipeline);
    auto *pipelineMetrics = new QGridLayout;
    pipelineMetrics->addWidget(metric("管线压力 / MPa", &pipelinePressureValue, "#38bdf8"), 0, 0);
    pipelineMetrics->addWidget(metric("管线流量 / m³/h", &pipelineFlowValue, "#34d399"), 0, 1);
    pipelineMetrics->addWidget(metric("泄漏状态", &leakValue, "#fbbf24"), 0, 2);
    pipelineLayout->addLayout(pipelineMetrics);
    pipelineTable = new QTableWidget(1, 6, pipeline);
    pipelineTable->setHorizontalHeaderLabels({"监测点", "压力 MPa", "流量 m³/h", "温度 C", "差压", "状态"});
    pipelineTable->horizontalHeader()->setStretchLastSection(true);
    pipelineTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    pipelineTable->setItem(0, 0, new QTableWidgetItem("管线-01"));
    for (int column = 1; column < 6; ++column)
        pipelineTable->setItem(0, column, new QTableWidgetItem("--"));
    pipelineLayout->addWidget(pipelineTable);
    auto *pipelineCharts = new QHBoxLayout;
    pipelinePressureChart = new TrendChart("管线压力趋势", "MPa", pipeline);
    pipelineFlowChart = new TrendChart("管线流量趋势", "m³/h", pipeline);
    pipelineCharts->addWidget(pipelinePressureChart);
    pipelineCharts->addWidget(pipelineFlowChart);
    pipelineLayout->addLayout(pipelineCharts);
    tabs->addTab(pipeline, "输油管道监测");
    auto *dcs = new QWidget(this);
    auto *dcsLayout = new QVBoxLayout(dcs);
    auto *dcsMetrics = new QGridLayout;
    dcsMetrics->addWidget(metric("反应釜温度 / C", &reactorTemperatureValue, "#fb7185"), 0, 0);
    dcsMetrics->addWidget(metric("储罐液位 / %", &tankLevelValue, "#fbbf24"), 0, 1);
    dcsMetrics->addWidget(metric("阀门状态", &valveValue, "#34d399"), 0, 2);
    dcsLayout->addLayout(dcsMetrics);
    dcsTable = new QTableWidget(3, 4, dcs);
    dcsTable->setHorizontalHeaderLabels({"控制对象", "当前值", "控制模式", "状态"});
    dcsTable->horizontalHeader()->setStretchLastSection(true);
    dcsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    const QStringList dcsObjects = {"反应釜-A 温度", "储罐-T01 液位", "进料阀-V01"};
    for (int row = 0; row < dcsObjects.size(); ++row) {
        dcsTable->setItem(row, 0, new QTableWidgetItem(dcsObjects[row]));
        dcsTable->setItem(row, 1, new QTableWidgetItem("--"));
        dcsTable->setItem(row, 2, new QTableWidgetItem(row == 2 ? "手动" : "自动"));
        dcsTable->setItem(row, 3, new QTableWidgetItem("等待采集"));
    }
    dcsLayout->addWidget(dcsTable);
    valveButton = new QPushButton("打开进料阀", dcs);
    connect(valveButton, &QPushButton::clicked, this, &MainWindow::toggleValve);
    dcsLayout->addWidget(valveButton, 0, Qt::AlignLeft);
    dcsLayout->addWidget(new QLabel("控制链路演示：按钮动作会记录操作日志，并更新阀门状态。接入真实 PLC 时在此处替换为 Modbus/OPC UA 命令。", dcs));
    tabs->addTab(dcs, "炼油厂 DCS");
    layout->addWidget(tabs);
    setStyleSheet("QMainWindow, QWidget { background: #0b1220; color: #cbd5e1; } QGroupBox { border: 1px solid #334155; margin-top: 8px; padding: 10px; } QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #cbd5e1; } QTableWidget { background: #111827; gridline-color: #334155; alternate-background-color: #172033; } QHeaderView::section, QTableCornerButton::section { background: #1e293b; color: #e2e8f0; padding: 6px; border: 0; } QTableWidget::item:selected { background: #1d4ed8; color: #ffffff; } QTabWidget::pane { border: 1px solid #334155; top: -1px; } QTabBar::tab { background: #172033; color: #94a3b8; padding: 9px 18px; min-width: 130px; border: 1px solid #334155; border-bottom: 0; } QTabBar::tab:selected { background: #1d4ed8; color: #ffffff; } QTabBar::tab:hover { background: #2563eb; color: #ffffff; } QPushButton { background: #1d4ed8; color: white; padding: 8px 14px; border-radius: 4px; border: 0; } QPushButton:hover { background: #2563eb; } QLineEdit, QSpinBox, QComboBox { background: #111827; color: #e2e8f0; border: 1px solid #475569; padding: 5px; }");
    setCentralWidget(centralWidget);
}

void MainWindow::toggleSimulation()
{
    // 每点击一次按钮，就在“运行模拟”和“停止模拟”之间切换。
    simulationRunning = !simulationRunning;
    if (simulationRunning) {
        service->startSimulation();
        simulationButton->setText("停止模拟");
        APP_LOG_INFO("请求启动模拟设备");
    } else {
        service->stop();
        simulationButton->setText("开始模拟");
        APP_LOG_INFO("请求停止模拟");
    }
}

void MainWindow::onSampleReady(const DeviceSample &sample)
{
    if (sample.scene == "输油管道监测") {
        pipelinePressureValue->setText(QString::number(sample.wellheadPressure, 'f', 2));
        pipelineFlowValue->setText(QString::number(sample.flowRate, 'f', 1));
        leakValue->setText(sample.status);
        leakValue->setStyleSheet(sample.status == "正常"
            ? "font-size: 24px; font-weight: bold; color: #34d399;"
            : "font-size: 24px; font-weight: bold; color: #fb7185;");
        pipelineTable->item(0, 1)->setText(QString::number(sample.wellheadPressure, 'f', 2));
        pipelineTable->item(0, 2)->setText(QString::number(sample.flowRate, 'f', 1));
        pipelineTable->item(0, 3)->setText(QString::number(sample.temperature, 'f', 1));
        pipelineTable->item(0, 4)->setText(QString::number(sample.wellheadPressure * 0.15, 'f', 2));
        pipelineTable->item(0, 5)->setText(sample.status);
        pipelinePressureChart->appendValue(sample.wellheadPressure);
        pipelineFlowChart->appendValue(sample.flowRate);
    } else if (sample.scene == "炼油厂 DCS") {
        reactorTemperatureValue->setText(QString::number(sample.temperature, 'f', 1));
        tankLevelValue->setText(QString::number(sample.liquidLevel, 'f', 1));
        dcsTable->item(0, 1)->setText(QString::number(sample.temperature, 'f', 1));
        dcsTable->item(1, 1)->setText(QString::number(sample.liquidLevel, 'f', 1));
        dcsTable->item(2, 1)->setText(valveOpen ? "100 %" : "0 %");
        for (int row = 0; row < dcsTable->rowCount(); ++row)
            dcsTable->item(row, 3)->setText("正常");
    }
    for (int row = 0; row < deviceTable->rowCount(); ++row) {
        if (deviceTable->item(row, 0)->text() != sample.deviceName)
            continue;
        deviceTable->item(row, 1)->setText(QString::number(sample.motorCurrent, 'f', 1));
        deviceTable->item(row, 2)->setText(QString::number(sample.lineVoltage, 'f', 1));
        deviceTable->item(row, 3)->setText(QString::number(sample.wellheadPressure, 'f', 2));
        deviceTable->item(row, 4)->setText(QString::number(sample.temperature, 'f', 1));
        deviceTable->item(row, 5)->setText(QString::number(sample.strokeCount));
        deviceTable->item(row, 6)->setText(QString::number(sample.flowRate, 'f', 1));
        deviceTable->item(row, 7)->setText(sample.status);
        if (sample.status == "异常")
            deviceTable->item(row, 7)->setForeground(QColor("#fb7185"));
        break;
    }
    pressureValue->setText(QString::number(sample.wellheadPressure, 'f', 2));
    flowValue->setText(QString::number(sample.flowRate, 'f', 1));
    levelValue->setText(QString::number(sample.liquidLevel, 'f', 1));
    pressureChart->appendValue(sample.wellheadPressure);
    flowChart->appendValue(sample.flowRate);
    if (service)
        service->saveSample(sample);
}

void MainWindow::toggleValve()
{
    if (operatorRole != "admin") {
        onDeviceFault("权限拒绝：当前操作员无权控制进料阀");
        return;
    }
    valveOpen = !valveOpen;
    valveValue->setText(valveOpen ? "已打开" : "已关闭");
    valveValue->setStyleSheet(valveOpen
        ? "font-size: 24px; font-weight: bold; color: #34d399;"
        : "font-size: 24px; font-weight: bold; color: #fbbf24;");
    valveButton->setText(valveOpen ? "关闭进料阀" : "打开进料阀");
    dcsTable->item(2, 3)->setText(valveOpen ? "已打开" : "已关闭");
    APP_LOG_INFO(QString("操作员下发控制命令：进料阀 %1").arg(valveOpen ? "打开" : "关闭"));
}

void MainWindow::openSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle("设备端点与权限配置");
    auto *layout = new QFormLayout(&dialog);
    auto *hostEdit = new QLineEdit(modbusHost, &dialog);
    auto *portSpin = new QSpinBox(&dialog);
    portSpin->setRange(1, 65535);
    portSpin->setValue(modbusPort);
    auto *roleBox = new QComboBox(&dialog);
    roleBox->addItem("管理员", "admin");
    roleBox->addItem("操作员", "operator");
    const int roleIndex = roleBox->findData(operatorRole);
    roleBox->setCurrentIndex(roleIndex >= 0 ? roleIndex : 0);
    layout->addRow("Modbus TCP 地址", hostEdit);
    layout->addRow("Modbus TCP 端口", portSpin);
    layout->addRow("当前角色", roleBox);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    modbusHost = hostEdit->text().trimmed();
    modbusPort = quint16(portSpin->value());
    operatorRole = roleBox->currentData().toString();
    QSettings settings("MarkMindStudy", "DeviceMonitor");
    settings.setValue("modbus/host", modbusHost);
    settings.setValue("modbus/port", modbusPort);
    settings.setValue("security/role", operatorRole);
    APP_LOG_INFO(QString("设备配置已保存：%1:%2，角色：%3")
                 .arg(modbusHost).arg(modbusPort)
                 .arg(operatorRole == "admin" ? "管理员" : "操作员"));
}

void MainWindow::connectModbusEndpoint()
{
    service->connectModbus(modbusHost, modbusPort);
    APP_LOG_INFO(QString("请求连接 Modbus TCP：%1:%2").arg(modbusHost).arg(modbusPort));
}

void MainWindow::showHistory()
{
    service->loadHistory(50);
}

void MainWindow::showHistoryRows(const QList<QStringList> &rows)
{
    QDialog dialog(this);
    dialog.setWindowTitle("历史设备数据");
    dialog.resize(720, 360);
    auto *layout = new QVBoxLayout(&dialog);
    auto *table = new QTableWidget(&dialog);
    table->setColumnCount(10);
    table->setHorizontalHeaderLabels({"设备", "电流", "电压", "井口压力", "温度", "冲程", "流量", "液位", "状态", "时间"});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        for (int column = 0; column < rows[row].size(); ++column)
            table->setItem(row, column,
                           new QTableWidgetItem(rows[row][column]));
    }

    layout->addWidget(table);
    dialog.exec();
}

void MainWindow::onDeviceFault(const QString &message)
{
    APP_LOG_ERROR(message);
    appendLog("异常：" + message);
    if (alarmList) {
        alarmList->insertItem(0, QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + message);
        while (alarmList->count() > 8)
            delete alarmList->takeItem(alarmList->count() - 1);
        alarmValue->setText(QString::number(alarmList->count()));
    }
}

void MainWindow::onStorageOpened(bool success, const QString &message)
{
    if (success)
        APP_LOG_INFO("SQLite 数据库已打开：" + message);
    else
        APP_LOG_ERROR("SQLite 打开失败：" + message);
}

void MainWindow::appendLog(const QString &message)
{
    // 日志统一加上时间，后续也会把日志写入 SQLite。
    const QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    logEdit->append(QString("[%1] %2").arg(time, message));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 关闭窗口时保存几何信息，下次启动时恢复。
    QSettings settings("MarkMindStudy", "DeviceMonitor");
    settings.setValue("windowGeometry", saveGeometry());
    if (service)
        service->shutdown();
    QMainWindow::closeEvent(event);
}

void MainWindow::updateConnectionState(bool connected)
{
    connectionLabel->setText(connected ? "● 采集线程运行中" : "● 采集线程已停止");
    connectionLabel->setStyleSheet(connected
        ? "color: #34d399; font-weight: bold"
        : "color: #f59e0b; font-weight: bold");
}
