#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "devicesample.h"

class QLabel;
class QPushButton;
class QTableWidget;
class QTextEdit;
class QCloseEvent;
class MonitoringService;
class TrendChart;
class QListWidget;
class QComboBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    // 点击按钮时启动或停止模拟设备。
    void toggleSimulation();
    void toggleValve();
    void openSettings();
    void connectModbusEndpoint();
    void onSampleReady(const DeviceSample &sample);
    void onDeviceFault(const QString &message);
    void onStorageOpened(bool success, const QString &message);
    void showHistoryRows(const QList<QStringList> &rows);
    // 打开窗口，查看已经保存到 SQLite 的历史数据。
    void showHistory();

private:
    // 窗口关闭时保存窗口大小和位置。
    void closeEvent(QCloseEvent *event) override;
    // 创建界面控件并把它们放进布局。
    void buildUi();
    // 把一条带时间的消息追加到日志框。
    void appendLog(const QString &message);
    // 更新界面上显示的连接状态。
    void updateConnectionState(bool connected);

    QPushButton *simulationButton = nullptr; //按钮
    QPushButton *historyButton = nullptr;     //历史数据按钮
    QPushButton *settingsButton = nullptr;
    QPushButton *tcpButton = nullptr;
    QPushButton *valveButton = nullptr;
    QLabel *connectionLabel = nullptr;          //状态文字
    QLabel *pressureValue = nullptr;
    QLabel *flowValue = nullptr;
    QLabel *levelValue = nullptr;
    QLabel *alarmValue = nullptr;
    QLabel *pipelinePressureValue = nullptr;
    QLabel *pipelineFlowValue = nullptr;
    QLabel *leakValue = nullptr;
    QLabel *reactorTemperatureValue = nullptr;
    QLabel *tankLevelValue = nullptr;
    QLabel *valveValue = nullptr;
    QTableWidget *deviceTable = nullptr;         //设备表格
    QTableWidget *pipelineTable = nullptr;
    QTableWidget *dcsTable = nullptr;
    QListWidget *alarmList = nullptr;
    QTextEdit *logEdit = nullptr;                     //日志框
    TrendChart *pressureChart = nullptr;
    TrendChart *flowChart = nullptr;
    TrendChart *pipelinePressureChart = nullptr;
    TrendChart *pipelineFlowChart = nullptr;
    MonitoringService *service = nullptr;
    bool simulationRunning = false;                 //记录当前是否正在模拟设备运行。
    bool valveOpen = false;
    QString modbusHost = "127.0.0.1";
    quint16 modbusPort = 502;
    QString operatorRole = "admin";
};

#endif
