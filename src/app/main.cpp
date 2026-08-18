#include <QApplication>
#include <QMetaType>

#include "devicesample.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    // QApplication 负责创建 Qt 应用，并启动界面事件循环。
    QApplication app(argc, argv);
    qRegisterMetaType<DeviceSample>("DeviceSample");

    // 创建主窗口。窗口内部会组装按钮、表格、日志等控件。
    MainWindow window;
    window.show();

    // 没有事件循环，窗口无法响应点击、重绘和定时器事件。
    return app.exec();
}
