#include "mainwindow.h"

#include "chartpage.h"
#include "commpage.h"
#include "monitorpage.h"

#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QSerialPort>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_port(new QSerialPort(this))
    , m_connected(false)
    , m_tabs(nullptr)
    , m_monitor(nullptr)
    , m_chart(nullptr)
    , m_comm(nullptr)
    , m_connChip(nullptr)
    , m_statusLeft(nullptr)
    , m_statusRight(nullptr)
    , m_demoTimer(new QTimer(this))
    , m_demoTick(0)
    , m_reconnectTimer(new QTimer(this))
    , m_idleTimer(new QTimer(this))
    , m_lastBaud(115200)
    , m_frames(0)
    , m_badFrames(0)
{
    buildUi();
    buildDemoScript();

    // 阈值全部以固件为准, 上位机不再提供参数设置, 这里用固件里的默认值
    m_demoEngine.setConfig(m_cfg);

    connect(m_port, &QSerialPort::readyRead, this, &MainWindow::onPortReadyRead);
    connect(m_port, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError e) {
        onPortError(int(e));
    });

    connect(m_demoTimer, &QTimer::timeout, this, &MainWindow::onDemoTick);
    m_demoTimer->setInterval(1500);

    m_reconnectTimer->setSingleShot(true);
    m_reconnectTimer->setInterval(3000);
    connect(m_reconnectTimer, &QTimer::timeout, this, &MainWindow::retryReconnect);

    // 打开串口后 8 秒还收不到任何字节, 就给出排查提示
    m_idleTimer->setSingleShot(true);
    m_idleTimer->setInterval(8000);
    connect(m_idleTimer, &QTimer::timeout, this, &MainWindow::checkIdle);

    connect(m_comm, &CommPage::openRequested, this, &MainWindow::openSerial);
    connect(m_comm, &CommPage::closeRequested, this, &MainWindow::closeSerial);
    connect(m_comm, &CommPage::demoChanged, this, &MainWindow::setDemoMode);

    updateChip();
    updateStatusBar();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("智能衣柜监控系统"));
    resize(1280, 800);
    setMinimumSize(1120, 700);

    // ---------------- 顶部标题栏 ----------------
    QFrame *header = new QFrame;
    header->setObjectName(QStringLiteral("Header"));
    header->setFixedHeight(66);

    QLabel *title = new QLabel(QStringLiteral("智能衣柜监控系统"), header);
    title->setObjectName(QStringLiteral("AppTitle"));

    QLabel *sub = new QLabel(QStringLiteral("SMART WARDROBE MONITOR  ·  Qt 上位机 V1.0"), header);
    sub->setObjectName(QStringLiteral("AppSub"));

    QVBoxLayout *titleBox = new QVBoxLayout;
    titleBox->setContentsMargins(0, 0, 0, 0);
    titleBox->setSpacing(1);
    titleBox->addWidget(title);
    titleBox->addWidget(sub);

    m_connChip = new QLabel(QStringLiteral("●  未连接"), header);
    m_connChip->setObjectName(QStringLiteral("Chip"));
    m_connChip->setAlignment(Qt::AlignCenter);

    QHBoxLayout *headerBox = new QHBoxLayout(header);
    headerBox->setContentsMargins(22, 0, 22, 0);
    headerBox->setSpacing(16);
    headerBox->addLayout(titleBox);
    headerBox->addStretch(1);
    headerBox->addWidget(m_connChip);

    // ---------------- 选项卡 ----------------
    m_monitor  = new MonitorPage(&m_cfg);
    m_chart    = new ChartPage(&m_cfg);
    m_comm     = new CommPage;

    m_tabs = new QTabWidget;
    m_tabs->setDocumentMode(true);
    m_tabs->tabBar()->setExpanding(false);
    m_tabs->setUsesScrollButtons(false);
    m_tabs->addTab(m_monitor, QStringLiteral("实时监控"));
    m_tabs->addTab(m_chart, QStringLiteral("数据曲线"));
    m_tabs->addTab(m_comm, QStringLiteral("通信设置"));

    QWidget *body = new QWidget;
    QVBoxLayout *bodyBox = new QVBoxLayout(body);
    bodyBox->setContentsMargins(20, 10, 20, 10);
    bodyBox->setSpacing(0);
    bodyBox->addWidget(m_tabs);

    QWidget *root = new QWidget;
    root->setObjectName(QStringLiteral("Root"));
    QVBoxLayout *rootBox = new QVBoxLayout(root);
    rootBox->setContentsMargins(0, 0, 0, 0);
    rootBox->setSpacing(0);
    rootBox->addWidget(header);
    rootBox->addWidget(body, 1);

    setCentralWidget(root);

    // ---------------- 状态栏 ----------------
    m_statusLeft = new QLabel(QStringLiteral("串口未打开 · 可在“通信设置”中连接设备，或勾选演示模式预览"));
    m_statusRight = new QLabel(QStringLiteral("已接收 0 帧"));

    statusBar()->setSizeGripEnabled(false);
    statusBar()->addWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusRight);
}

void MainWindow::buildDemoScript()
{
    // 40 个节拍 x 1.5s = 60 秒, 覆盖待机 / 靠近 / 使用 / 通风 / 报警 / 离开全过程
    m_demoSteps.clear();

    for (int i = 0; i < 6; ++i)
        m_demoSteps.append({92.3, 24, 48});
    for (int i = 0; i < 2; ++i)
        m_demoSteps.append({33.5 - i, 24, 48});
    for (int i = 0; i < 6; ++i)
        m_demoSteps.append({30.2, 24, 48});
    for (int i = 0; i < 6; ++i)
        m_demoSteps.append({28.7, 26, 79});
    for (int i = 0; i < 6; ++i)
        m_demoSteps.append({27.9, 31, 81});
    for (int i = 0; i < 4; ++i)
        m_demoSteps.append({29.4, 24, 55});
    for (int i = 0; i < 4; ++i)
        m_demoSteps.append({31.0, 24, 52});
    for (int i = 0; i < 6; ++i)
        m_demoSteps.append({95.4, 24, 50});
}

void MainWindow::openSerial(const QString &port, int baud)
{
    if (m_demoTimer->isActive())
        m_comm->setDemoChecked(false);

    if (port.isEmpty())
    {
        m_comm->setConnected(false, QStringLiteral("未选择串口"));
        m_statusLeft->setText(QStringLiteral("没有可用串口，请检查 USB 转串口连接后点击“刷新”"));
        return;
    }

    if (m_port->isOpen())
        m_port->close();

    m_port->setPortName(port);

    if (!m_port->open(QIODevice::ReadWrite))
    {
        m_connected = false;
        m_comm->setConnected(false, QStringLiteral("打开失败：%1").arg(m_port->errorString()));
        m_statusLeft->setText(QStringLiteral("串口 %1 打开失败：%2").arg(port, m_port->errorString()));
        updateChip();

        if (m_comm->autoReconnect())
        {
            m_lastPort = port;
            m_lastBaud = baud;
            m_reconnectTimer->start();
        }
        return;
    }

    // 参数放到 open 之后再设一遍: 个别 USB 转串口驱动会忽略 open 之前的设置
    m_port->setBaudRate(baud);
    m_port->setDataBits(QSerialPort::Data8);
    m_port->setParity(QSerialPort::NoParity);
    m_port->setStopBits(QSerialPort::OneStop);
    m_port->setFlowControl(QSerialPort::NoFlowControl);

    // 拉低 DTR/RTS: CH340 的一键下载电路会把 DTR 接到复位脚,
    // 打开串口时默认拉高会让单片机一直停在复位状态, 表现为"串口打开了但一帧数据都没有"
    m_port->setDataTerminalReady(false);
    m_port->setRequestToSend(false);

    m_port->clear();

    m_buffer.clear();
    m_rxBytes  = 0;
    m_openMs   = QDateTime::currentMSecsSinceEpoch();
    m_connected = true;
    m_lastPort  = port;
    m_lastBaud  = baud;

    m_comm->selectPort(port);
    m_comm->setConnected(true, QStringLiteral("已连接 %1 · %2").arg(port).arg(baud));
    m_comm->setRxBytes(0);
    m_comm->setDiag(QStringLiteral("等待下位机上报，正常情况每 2 秒一帧"), false);
    m_statusLeft->setText(QStringLiteral("已连接 %1 · %2 8N1 · 等待下位机上报").arg(port).arg(baud));
    updateChip();

    m_idleTimer->start();
}

void MainWindow::closeSerial()
{
    m_reconnectTimer->stop();
    m_idleTimer->stop();

    if (m_port->isOpen())
        m_port->close();

    m_connected = false;
    m_comm->setConnected(false, QStringLiteral("串口未打开"));
    m_statusLeft->setText(QStringLiteral("串口已关闭"));
    updateChip();
}

void MainWindow::setDemoMode(bool on)
{
    if (on)
    {
        if (m_connected)
            closeSerial();

        m_demoTick = 0;
        m_frames = 0;
        m_badFrames = 0;
        m_lastTime.clear();
        m_lastUptime.clear();
        updateStatusBar();

        m_demoEngine.reset();
        m_demoEngine.setConfig(m_cfg);
        m_monitor->reset();
        m_chart->clearData();
        m_comm->setStats(0, 0, QStringLiteral("--"), QStringLiteral("--"));
        m_comm->setRxBytes(0);
        m_comm->setDiag(QStringLiteral("演示模式：数据由本机按真实报文格式生成"), false);

        m_demoTimer->start();
        m_statusLeft->setText(QStringLiteral("演示模式：按真实报文格式生成数据，未连接实际设备"));
        onDemoTick();
    }
    else
    {
        m_demoTimer->stop();
        m_statusLeft->setText(m_connected
                              ? QStringLiteral("已连接 %1 · %2 8N1").arg(m_lastPort).arg(m_lastBaud)
                              : QStringLiteral("串口未打开 · 可在“通信设置”中连接设备，或勾选演示模式预览"));
    }

    updateChip();
}

void MainWindow::onPortReadyRead()
{
    const QByteArray chunk = m_port->readAll();
    m_rxBytes += chunk.size();
    m_comm->setRxBytes(m_rxBytes);

    if (m_rxBytes > 0 && m_idleTimer->isActive())
        m_idleTimer->stop();

    m_buffer.append(chunk);

    int guard = 0;
    while (guard++ < 200)
    {
        const int idx = m_buffer.indexOf('\n');
        if (idx < 0)
            break;

        const QByteArray raw = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        processLine(QString::fromLocal8Bit(raw).trimmed(), raw);
    }

    // 长时间收不到换行, 防止缓冲区无限增长
    if (m_buffer.size() > 8192)
        m_buffer.clear();
}

void MainWindow::onPortError(int error)
{
    const QSerialPort::SerialPortError e = QSerialPort::SerialPortError(error);

    if (e == QSerialPort::NoError)
        return;

    if (!m_connected)
        return;

    if (e == QSerialPort::ResourceError || e == QSerialPort::DeviceNotFoundError
            || e == QSerialPort::PermissionError)
    {
        m_connected = false;
        if (m_port->isOpen())
            m_port->close();

        m_comm->setConnected(false, QStringLiteral("设备已断开"));
        m_statusLeft->setText(QStringLiteral("串口连接已断开：%1").arg(m_port->errorString()));
        updateChip();

        if (m_comm->autoReconnect() && !m_lastPort.isEmpty())
            m_reconnectTimer->start();
    }
}

void MainWindow::retryReconnect()
{
    if (m_connected || m_lastPort.isEmpty() || m_demoTimer->isActive())
        return;

    m_statusLeft->setText(QStringLiteral("正在尝试重连 %1 …").arg(m_lastPort));
    openSerial(m_lastPort, m_lastBaud);
}

void MainWindow::processLine(const QString &line, const QByteArray &raw)
{
    if (line.isEmpty())
        return;

    Telemetry t;
    const bool ok = TelemetryParser::parseLine(line, &t);

    if (ok)
    {
        m_comm->appendLine(line, true);
    }
    else
    {
        // 解析不了的行把原始字节也打出来, 波特率不对时能一眼看出是乱码
        QString shown = line;
        if (!raw.isEmpty())
        {
            shown += QStringLiteral("   [HEX %1]")
                         .arg(QString::fromLatin1(raw.toHex(' ').left(96)));
        }
        m_comm->appendLine(shown, false);

        ++m_badFrames;
        m_comm->setStats(m_frames, m_badFrames,
                         m_lastUptime.isEmpty() ? QStringLiteral("--") : m_lastUptime,
                         m_lastTime.isEmpty() ? QStringLiteral("--") : m_lastTime);
        m_comm->setDiag(QStringLiteral("收到 %1 字节，但报文格式对不上：请确认波特率为 115200，"
                                       "或查看下面带 [HEX] 的行是否乱码")
                            .arg(m_rxBytes), true);
        return;
    }

    ++m_frames;
    m_lastTime = QTime::currentTime().toString(QStringLiteral("hh:mm:ss"));
    m_lastUptime = TelemetryParser::formatUptime(t.deviceMs);
    m_comm->setStats(m_frames, m_badFrames, m_lastUptime, m_lastTime);

    if (m_frames == 1)
        m_comm->setDiag(QStringLiteral("通信正常，正在按 2 秒一帧接收"), false);

    handleFrame(t);
    updateStatusBar();
}

// 打开串口后长时间没有任何字节进来, 给出可执行的排查顺序
void MainWindow::checkIdle()
{
    if (!m_connected || m_rxBytes > 0)
        return;

    m_statusLeft->setText(QStringLiteral("已打开 %1，但 8 秒内没有收到任何字节").arg(m_lastPort));
    m_comm->setDiag(QStringLiteral(
        "已打开串口但没有收到任何字节，按顺序检查：\n"
        "1) 下位机的 TX 要接 USB 转串口的 RX（交叉连接），GND 必须共地；\n"
        "2) 下位机是否已复位运行（OLED 是否点亮），重新按一下复位键；\n"
        "3) 串口是否被串口助手等其它软件占用，先关掉它们再点“刷新”；\n"
        "4) 换一个 USB 口或换一根数据线（有些线只供电不传数据）。"), true);
}

void MainWindow::handleFrame(const Telemetry &t)
{
    m_monitor->onFrame(t);
    m_chart->onFrame(t);
}

void MainWindow::onDemoTick()
{
    if (m_demoSteps.isEmpty())
        return;

    const DemoStep &step = m_demoSteps.at(m_demoTick % m_demoSteps.size());

    Telemetry t;
    t.distValid = true;
    t.distCm    = step.dist;
    t.envValid  = true;
    t.tempC     = step.temp;
    t.humi      = step.humi;
    t.dht       = QStringLiteral("OK");
    t.deviceMs  = quint32(m_demoTick) * 1500U;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_demoEngine.update(t, now);
    const LogicState &st = m_demoEngine.state();

    const bool present = (st.person == PersonGuess::Present);
    t.servoDeg  = (present || st.envHigh) ? 180 : 0;
    t.fanOn     = st.envHigh;
    t.alarmOn   = st.alarmActive;
    t.buzzerOn  = st.alarmActive && ((m_demoTick % 4) != 0);
    t.raw = QStringLiteral("[t=%1ms] servo_cmd=%2deg fan=%3 dist=%4cm temp=%5C humi=%6%RH "
                           "dht=OK alarm=%7 buzzer=%8")
                .arg(t.deviceMs)
                .arg(t.servoDeg)
                .arg(t.fanOn ? QStringLiteral("ON") : QStringLiteral("OFF"))
                .arg(QString::number(step.dist, 'f', 1))
                .arg(t.tempC)
                .arg(t.humi)
                .arg(t.alarmOn ? QStringLiteral("ON") : QStringLiteral("OFF"))
                .arg(t.buzzerOn ? QStringLiteral("ON") : QStringLiteral("OFF"));

    processLine(t.raw);
    ++m_demoTick;
}

void MainWindow::updateChip()
{
    QString text;
    QString css;

    if (m_demoTimer->isActive())
    {
        text = QStringLiteral("●  演示模式 · 未连接设备");
        css = QStringLiteral("background:rgba(245,158,11,0.16);color:#FBBF24;"
                             "border:1px solid rgba(245,158,11,0.45);");
    }
    else if (m_connected)
    {
        text = QStringLiteral("●  %1 · %2").arg(m_lastPort).arg(m_lastBaud);
        css = QStringLiteral("background:rgba(22,163,74,0.16);color:#6EE7A8;"
                             "border:1px solid rgba(22,163,74,0.45);");
    }
    else
    {
        text = QStringLiteral("●  未连接");
        css = QStringLiteral("background:rgba(255,255,255,0.07);color:#A9B9CD;"
                             "border:1px solid rgba(255,255,255,0.14);");
    }

    m_connChip->setText(text);
    m_connChip->setStyleSheet(css
                              + QStringLiteral("border-radius:13px;padding:5px 14px;font-size:12px;"));
}

void MainWindow::updateStatusBar()
{
    const QString right = QStringLiteral("已接收 %1 帧 · 异常 %2 帧 · 最后更新 %3")
                              .arg(m_frames)
                              .arg(m_badFrames)
                              .arg(m_lastTime.isEmpty() ? QStringLiteral("--:--:--") : m_lastTime);
    m_statusRight->setText(right);
}
