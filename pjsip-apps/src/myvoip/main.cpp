#include <QApplication>
#include <QFile>
#include <QFont>

#include "MainWindow.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
    // 让进程 DPI 感知，避免 Windows 缩放窗口导致界面被裁切
#ifdef Q_OS_WIN
    SetProcessDPIAware();
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName("MyVoip");
    QApplication::setOrganizationName("BUPT-VoIP");

    QFont f("Microsoft YaHei UI", 9);
    app.setFont(f);

    QFile qss(":/app.qss");
    if (qss.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    MainWindow w;
    w.show();
    return app.exec();
}
