#include "mainwindow.h"

#include <QApplication>
#include <QWebEngineSettings>
#include <QFileDialog>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    {
        // 1. 预热 Chromium（隐藏窗口，瞬间完成）
        QWebEngineView dummy;
        dummy.load(QUrl("about:blank"));
        a.processEvents(QEventLoop::AllEvents, 50);   // 50 ms 足够

        // 2. 启用磁盘缓存（全局生效）
        auto *prof = QWebEngineProfile::defaultProfile();
        prof->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        prof->setCachePath(QDir::currentPath() + "/webcache");
        prof->setPersistentStoragePath(QDir::currentPath() + "/webstore");
    }

    MainWindow w;
    w.setWindowTitle("数据管理总站");
    // w.show();
    return a.exec();
}
