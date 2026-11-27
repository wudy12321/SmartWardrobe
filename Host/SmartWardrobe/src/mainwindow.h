#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QByteArray>
#include <QString>
#include <QVector>
#include "logicengine.h"
#include "telemetry.h"

QT_BEGIN_NAMESPACE
class QLabel;
class QSerialPort;
class QTabWidget;
class QTimer;
QT_END_NAMESPACE

class MonitorPage;
class ChartPage;
class CommPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void openSerial(const QString &port, int baud);
    void closeSerial();
    void setDemoMode(bool on);
    void onPortReadyRead();
    void onPortError(int error);
    void onDemoTick();
    void retryReconnect();
    void checkIdle();

private:
    struct DemoStep
    {
        double dist;
        int    temp;
        int    humi;
    };

    void buildUi();
    void buildDemoScript();

    void processLine(const QString &line, const QByteArray &raw = QByteArray());
    void handleFrame(const Telemetry &t);
    void updateChip();
    void updateStatusBar();

    QSerialPort *m_port;
    QByteArray   m_buffer;
    bool         m_connected;

    QTabWidget   *m_tabs;
    MonitorPage  *m_monitor;
    ChartPage    *m_chart;
    CommPage     *m_comm;

    QLabel *m_connChip;
    QLabel *m_statusLeft;
    QLabel *m_statusRight;

    WardrobeConfig   m_cfg;
    LogicEngine      m_demoEngine;
    QVector<DemoStep> m_demoSteps;
    QTimer          *m_demoTimer;
    int              m_demoTick;

    QTimer  *m_reconnectTimer;
    QTimer  *m_idleTimer;
    qint64   m_rxBytes = 0;
    qint64   m_openMs = 0;
    QString  m_lastPort;
    int      m_lastBaud;

    int      m_frames;
    int      m_badFrames;
    QString  m_lastTime;
    QString  m_lastUptime;
};

#endif // MAINWINDOW_H
