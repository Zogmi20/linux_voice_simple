#include <QApplication>
#include <QFile>
#include "mainwindow.h"
//#include "MockBackend.h"
#include "LogManager.h"
#include "RealBackend.h"


int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QFile qss(":/style.qss");
    if (qss.open(QIODevice::ReadOnly))
            qApp->setStyleSheet(qss.readAll());
//    auto *backend = new MockBackend(&app);
    auto *backend = new RealBackend(&app); //the real data
    LogManager::instance()->log("BOOT", "Frontend started (Mock mode)");
    MainWindow w(backend);
    w.show();
    return app.exec();
}
