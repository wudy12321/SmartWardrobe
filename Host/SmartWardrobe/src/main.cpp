#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QFont>

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SmartWardrobe"));
    app.setOrganizationName(QStringLiteral("SmartWardrobe"));
    app.setApplicationDisplayName(QStringLiteral("智能衣柜监控系统"));

    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPointSize(10);
    app.setFont(font);

    QFile qss(QStringLiteral(":/style.qss"));
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    qRegisterMetaType<Telemetry>("Telemetry");

    MainWindow window;
    window.show();

    return app.exec();
}
