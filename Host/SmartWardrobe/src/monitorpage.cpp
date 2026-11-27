#include "monitorpage.h"

#include "widgets.h"

#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
QString number1(double value)
{
    return QString::number(value, 'f', 1);
}
}

MonitorPage::MonitorPage(WardrobeConfig *cfg, QWidget *parent)
    : QWidget(parent)
    , m_cfg(cfg)
{
    m_engine.setConfig(*cfg);

    // ---------------- 指标卡 ----------------
    m_tempCard   = new MetricCard(QStringLiteral("柜内温度"), QStringLiteral("℃"), this);
    m_humiCard   = new MetricCard(QStringLiteral("柜内湿度"), QStringLiteral("%RH"), this);
    m_distCard   = new MetricCard(QStringLiteral("门前距离"), QStringLiteral("cm"), this);
    m_personCard = new MetricCard(QStringLiteral("人员状态"), QString(), this);

    m_tempCard->setValue(QStringLiteral("--"));
    m_humiCard->setValue(QStringLiteral("--"));
    m_distCard->setValue(QStringLiteral("--"));
    m_personCard->setValue(QStringLiteral("未知"));

    QHBoxLayout *cards = new QHBoxLayout;
    cards->setContentsMargins(0, 0, 0, 0);
    cards->setSpacing(14);
    cards->addWidget(m_tempCard);
    cards->addWidget(m_humiCard);
    cards->addWidget(m_distCard);
    cards->addWidget(m_personCard);

    // ---------------- 执行机构 ----------------
    QFrame *actuatorCard = new QFrame(this);
    actuatorCard->setObjectName(QStringLiteral("Card"));

    QLabel *actuatorTitle = new QLabel(QStringLiteral("执行机构状态"), actuatorCard);
    actuatorTitle->setObjectName(QStringLiteral("CardTitle"));

    QLabel *actuatorHint = new QLabel(QStringLiteral("下位机实时上报"), actuatorCard);
    actuatorHint->setObjectName(QStringLiteral("Hint"));

    QHBoxLayout *actuatorHead = new QHBoxLayout;
    actuatorHead->setContentsMargins(0, 0, 0, 0);
    actuatorHead->addWidget(actuatorTitle);
    actuatorHead->addStretch(1);
    actuatorHead->addWidget(actuatorHint);

    m_doorRow   = new StateRow(QStringLiteral("柜门舵机"), actuatorCard);
    m_fanRow    = new StateRow(QStringLiteral("通风风扇"), actuatorCard);
    m_lightRow  = new StateRow(QStringLiteral("柜内照明"), actuatorCard);
    m_alarmRow  = new StateRow(QStringLiteral("报警标志"), actuatorCard);
    m_buzzerRow = new StateRow(QStringLiteral("蜂鸣器"), actuatorCard);

    m_doorRow->setNeutral(QStringLiteral("未知"));
    m_fanRow->setNeutral(QStringLiteral("未知"));
    m_lightRow->setNeutral(QStringLiteral("未知"));
    m_alarmRow->setNeutral(QStringLiteral("未知"));
    m_buzzerRow->setNeutral(QStringLiteral("未知"));

    QVBoxLayout *actuatorBox = new QVBoxLayout(actuatorCard);
    actuatorBox->setContentsMargins(16, 14, 16, 16);
    actuatorBox->setSpacing(8);
    actuatorBox->addLayout(actuatorHead);
    actuatorBox->addSpacing(4);
    actuatorBox->addWidget(m_doorRow);
    actuatorBox->addWidget(m_fanRow);
    actuatorBox->addWidget(m_lightRow);
    actuatorBox->addWidget(m_alarmRow);
    actuatorBox->addWidget(m_buzzerRow);

    QLabel *actuatorFoot = new QLabel(
        QStringLiteral("柜门 = 有人或环境超限 · 风扇 = 环境超限 · 照明 = 有人"), actuatorCard);
    actuatorFoot->setObjectName(QStringLiteral("Hint"));
    actuatorFoot->setWordWrap(true);
    actuatorBox->addSpacing(2);
    actuatorBox->addWidget(actuatorFoot);

    // ---------------- 自动控制逻辑 ----------------
    QFrame *logicCard = new QFrame(this);
    logicCard->setObjectName(QStringLiteral("Card"));

    QLabel *logicTitle = new QLabel(QStringLiteral("自动控制逻辑"), logicCard);
    logicTitle->setObjectName(QStringLiteral("CardTitle"));

    m_modeBar = new QFrame(logicCard);
    m_modeBar->setObjectName(QStringLiteral("ModeBar"));
    m_modeText = new QLabel(QStringLiteral("等待数据"), m_modeBar);
    m_modeText->setObjectName(QStringLiteral("ModeText"));
    m_modeHint = new QLabel(QStringLiteral("连接设备后开始判定"), m_modeBar);
    m_modeHint->setObjectName(QStringLiteral("ModeHint"));
    m_modeHint->setWordWrap(true);

    QVBoxLayout *modeBox = new QVBoxLayout(m_modeBar);
    modeBox->setContentsMargins(14, 10, 14, 10);
    modeBox->setSpacing(2);
    modeBox->addWidget(m_modeText);
    modeBox->addWidget(m_modeHint);

    m_nearRow       = new TimerRow(QStringLiteral("人员接近确认"), logicCard);
    m_farRow        = new TimerRow(QStringLiteral("离开延时关柜"), logicCard);
    m_alarmTimerRow = new TimerRow(QStringLiteral("环境异常计时"), logicCard);

    m_nearRow->setNeutral(QStringLiteral("距离 -- cm，判定线 %1 cm").arg(cfg->nearCm),
                          QStringLiteral("未触发"));
    m_farRow->setNeutral(QStringLiteral("确认无人后 %1 秒自动关柜")
                         .arg(number1(cfg->farSec)), QStringLiteral("未触发"));
    m_alarmTimerRow->setNeutral(QStringLiteral("温度 -- ℃ / 湿度 -- %RH"),
                                QStringLiteral("未知"));

    QVBoxLayout *logicBox = new QVBoxLayout(logicCard);
    logicBox->setContentsMargins(16, 14, 16, 16);
    logicBox->setSpacing(8);
    logicBox->addWidget(logicTitle);
    logicBox->addSpacing(2);
    logicBox->addWidget(m_modeBar);
    logicBox->addWidget(m_nearRow);
    logicBox->addWidget(m_farRow);
    logicBox->addWidget(m_alarmTimerRow);

    QLabel *logicFoot = new QLabel(
        QStringLiteral("判定条件与固件一致：40/60 cm、2/5 s、28 ℃、75 %RH、6 s"), logicCard);
    logicFoot->setObjectName(QStringLiteral("Hint"));
    logicFoot->setWordWrap(true);
    logicBox->addSpacing(2);
    logicBox->addWidget(logicFoot);

    QHBoxLayout *middle = new QHBoxLayout;
    middle->setContentsMargins(0, 0, 0, 0);
    middle->setSpacing(14);
    middle->addWidget(actuatorCard, 5);
    middle->addWidget(logicCard, 4);

    // ---------------- 最新数据帧 ----------------
    QFrame *frameCard = new QFrame(this);
    frameCard->setObjectName(QStringLiteral("Card"));

    QLabel *frameTitle = new QLabel(QStringLiteral("最新数据帧"), frameCard);
    frameTitle->setObjectName(QStringLiteral("CardTitle"));

    m_rawLine = new QLabel(QStringLiteral("尚未接收到数据，请在“通信设置”中打开串口。"), frameCard);
    m_rawLine->setObjectName(QStringLiteral("Mono"));
    m_rawLine->setWordWrap(true);
    m_rawLine->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_uptime = new QLabel(QStringLiteral("设备运行 --"), frameCard);
    m_uptime->setObjectName(QStringLiteral("Hint"));
    m_updated = new QLabel(QStringLiteral("更新于 --:--:--"), frameCard);
    m_updated->setObjectName(QStringLiteral("Hint"));

    QVBoxLayout *frameInfo = new QVBoxLayout;
    frameInfo->setContentsMargins(0, 0, 0, 0);
    frameInfo->setSpacing(2);
    frameInfo->addWidget(m_uptime, 0, Qt::AlignRight);
    frameInfo->addWidget(m_updated, 0, Qt::AlignRight);

    QVBoxLayout *frameLeft = new QVBoxLayout;
    frameLeft->setContentsMargins(0, 0, 0, 0);
    frameLeft->setSpacing(6);
    frameLeft->addWidget(frameTitle);
    frameLeft->addWidget(m_rawLine);

    QHBoxLayout *frameBox = new QHBoxLayout(frameCard);
    frameBox->setContentsMargins(16, 12, 16, 12);
    frameBox->setSpacing(18);
    frameBox->addLayout(frameLeft, 1);
    frameBox->addLayout(frameInfo, 0);

    // ---------------- 页面总布局 ----------------
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);
    root->addLayout(cards);
    root->addLayout(middle, 1);
    root->addWidget(frameCard);

    updateBanner();

    // 下位机每 2 s 上报一帧, 用 200 ms 的本地时钟让倒计时和进度条连续变化
    m_clock = new QTimer(this);
    m_clock->setInterval(200);
    connect(m_clock, &QTimer::timeout, this, [this]() {
        if (!m_hasData)
            return;

        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now - m_lastFrameMs > 6000)      //超过 6 s 没有新帧就冻结倒计时
            return;

        m_engine.update(m_last, now);
        updateTimers(m_last);
        updateBanner();
    });
    m_clock->start();
}

void MonitorPage::applyConfig()
{
    m_engine.setConfig(*m_cfg);
}

void MonitorPage::reset()
{
    m_engine.reset();
    m_hasData = false;

    m_tempCard->setValue(QStringLiteral("--"));
    m_tempCard->setBadge(QString(), Qt::transparent);
    m_humiCard->setValue(QStringLiteral("--"));
    m_humiCard->setBadge(QString(), Qt::transparent);
    m_distCard->setValue(QStringLiteral("--"));
    m_distCard->setBadge(QString(), Qt::transparent);
    m_personCard->setValue(QStringLiteral("未知"));
    m_personCard->setBadge(QString(), Qt::transparent);

    m_doorRow->setNeutral(QStringLiteral("未知"));
    m_fanRow->setNeutral(QStringLiteral("未知"));
    m_lightRow->setNeutral(QStringLiteral("未知"));
    m_alarmRow->setNeutral(QStringLiteral("未知"));
    m_buzzerRow->setNeutral(QStringLiteral("未知"));

    m_nearRow->setNeutral(QStringLiteral("距离 -- cm，判定线 %1 cm").arg(m_cfg->nearCm),
                          QStringLiteral("未触发"));
    m_farRow->setNeutral(QStringLiteral("确认无人后 %1 秒自动关柜")
                         .arg(number1(m_cfg->farSec)), QStringLiteral("未触发"));
    m_alarmTimerRow->setNeutral(QStringLiteral("温度 -- ℃ / 湿度 -- %RH"),
                                QStringLiteral("未知"));

    m_rawLine->setText(QStringLiteral("尚未接收到数据，请在“通信设置”中打开串口。"));
    m_uptime->setText(QStringLiteral("设备运行 --"));
    m_updated->setText(QStringLiteral("更新于 --:--:--"));

    updateBanner();
}

void MonitorPage::onFrame(const Telemetry &t)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    m_last = t;
    m_hasData = true;
    m_lastFrameMs = now;

    m_engine.update(t, now);

    updateCards(t);
    updateActuators(t);
    updateTimers(t);
    updateBanner();

    m_rawLine->setText(t.raw);
    m_uptime->setText(QStringLiteral("设备运行 %1").arg(TelemetryParser::formatUptime(t.deviceMs)));
    m_updated->setText(QStringLiteral("更新于 %1").arg(QTime::currentTime().toString(QStringLiteral("hh:mm:ss"))));
}

void MonitorPage::updateCards(const Telemetry &t)
{
    const QColor green(0x16, 0xA3, 0x4A);
    const QColor amber(0xD9, 0x77, 0x06);
    const QColor gray(0x8A, 0x97, 0xAB);
    const QColor blue(0x25, 0x63, 0xEB);

    // 温度
    if (t.envValid)
    {
        m_tempCard->setValue(QString::number(t.tempC));
        const bool high = (double(t.tempC) >= m_cfg->tempHigh);
        m_tempCard->setBadge(high ? QStringLiteral("偏高") : QStringLiteral("正常"),
                             high ? amber : green);
        m_tempCard->setSub(QStringLiteral("上限 %1 ℃").arg(number1(m_cfg->tempHigh)),
                           high ? amber : QColor());
    }
    else
    {
        m_tempCard->setValue(QStringLiteral("--"));
        m_tempCard->setBadge(QStringLiteral("无数据"), gray);
        m_tempCard->setSub(QStringLiteral("DHT11 状态：%1").arg(t.dht), gray);
    }

    // 湿度
    if (t.envValid)
    {
        m_humiCard->setValue(QString::number(t.humi));
        const bool high = (t.humi >= m_cfg->humiHigh);
        m_humiCard->setBadge(high ? QStringLiteral("偏高") : QStringLiteral("正常"),
                             high ? amber : green);
        m_humiCard->setSub(QStringLiteral("上限 %1 %RH").arg(m_cfg->humiHigh),
                           high ? amber : QColor());
    }
    else
    {
        m_humiCard->setValue(QStringLiteral("--"));
        m_humiCard->setBadge(QStringLiteral("无数据"), gray);
        m_humiCard->setSub(QStringLiteral("DHT11 状态：%1").arg(t.dht), gray);
    }

    // 距离
    if (t.distValid)
    {
        m_distCard->setValue(number1(t.distCm));
        const bool near = (t.distCm < m_cfg->nearCm);
        m_distCard->setBadge(near ? QStringLiteral("靠近") : QStringLiteral("较远"),
                             near ? blue : green);
        m_distCard->setSub(QStringLiteral("靠近 %1 · 离开 %2 cm")
                           .arg(m_cfg->nearCm).arg(m_cfg->farCm));
    }
    else
    {
        m_distCard->setValue(QStringLiteral("--"));
        m_distCard->setBadge(QStringLiteral("无效"), gray);
        m_distCard->setSub(QStringLiteral("超声波未回波，按远处理"), gray);
    }

    // 人员
    const LogicState &st = m_engine.state();
    switch (st.person)
    {
    case PersonGuess::Present:
        m_personCard->setValue(QStringLiteral("有人"));
        m_personCard->setBadge(QStringLiteral("已确认"), green);
        break;
    case PersonGuess::Absent:
        m_personCard->setValue(QStringLiteral("无人"));
        m_personCard->setBadge(QStringLiteral("已确认"), gray);
        break;
    default:
        m_personCard->setValue(QStringLiteral("未知"));
        m_personCard->setBadge(QStringLiteral("判定中"), amber);
        break;
    }
    m_personCard->setSub(QStringLiteral("靠近 %1 cm / %2 s 确认")
                         .arg(m_cfg->nearCm).arg(number1(m_cfg->nearSec)));
}

void MonitorPage::updateActuators(const Telemetry &t)
{
    const QColor green(0x16, 0xA3, 0x4A);
    const QColor blue(0x25, 0x63, 0xEB);
    const QColor red(0xDC, 0x26, 0x26);

    const bool open = (t.servoDeg >= 90);
    m_doorRow->setState(open,
                        QStringLiteral("开启 · %1°").arg(t.servoDeg),
                        QStringLiteral("关闭 · %1°").arg(t.servoDeg),
                        blue);

    m_fanRow->setState(t.fanOn,
                       QStringLiteral("运行 · 50%"),
                       QStringLiteral("停止"),
                       green);

    const LogicState &st = m_engine.state();
    if (st.person == PersonGuess::Unknown)
        m_lightRow->setNeutral(QStringLiteral("未知"));
    else
        m_lightRow->setState(st.person == PersonGuess::Present,
                             QStringLiteral("点亮"),
                             QStringLiteral("熄灭"),
                             QColor(0xD9, 0x77, 0x06));

    m_alarmRow->setState(t.alarmOn,
                         QStringLiteral("报警中"),
                         QStringLiteral("正常"),
                         red);

    m_buzzerRow->setState(t.buzzerOn,
                          QStringLiteral("鸣叫"),
                          QStringLiteral("静音"),
                          red);
}

void MonitorPage::updateTimers(const Telemetry &t)
{
    const LogicState &st = m_engine.state();
    const QColor green(0x16, 0xA3, 0x4A);
    const QColor blue(0x25, 0x63, 0xEB);
    const QColor amber(0xD9, 0x77, 0x06);
    const QColor red(0xDC, 0x26, 0x26);

    // 接近确认
    if (st.person == PersonGuess::Present)
    {
        m_nearRow->setData(QStringLiteral("距离 %1 cm，人员已确认，柜门开启")
                           .arg(t.distValid ? number1(t.distCm) : QStringLiteral("--")),
                           1.0, QStringLiteral("已确认"), green);
    }
    else if (st.nearCounting)
    {
        m_nearRow->setData(QStringLiteral("距离 %1 cm，还需 %2 s 确认")
                           .arg(number1(t.distCm))
                           .arg(number1(st.nearRemainMs / 1000.0)),
                           st.nearProgress, QStringLiteral("计时中"), blue);
    }
    else
    {
        m_nearRow->setData(QStringLiteral("距离 %1 cm，判定线 %2 cm")
                           .arg(t.distValid ? number1(t.distCm) : QStringLiteral("--"))
                           .arg(m_cfg->nearCm),
                           0.0, QStringLiteral("未触发"), QColor(0x8A, 0x97, 0xAB));
    }

    // 离开延时
    if (st.farCounting && st.person == PersonGuess::Present)
    {
        const double elapsed = m_cfg->farSec - st.farRemainMs / 1000.0;
        m_farRow->setData(QStringLiteral("人员已离开 %1 s / %2 s，剩余 %3 s 关闭")
                          .arg(number1(qMax(0.0, elapsed)))
                          .arg(number1(m_cfg->farSec))
                          .arg(number1(st.farRemainMs / 1000.0)),
                          m_cfg->farSec > 0.0 ? elapsed / m_cfg->farSec : 1.0,
                          QStringLiteral("倒计时"), amber);
    }
    else if (st.person == PersonGuess::Absent)
    {
        m_farRow->setData(QStringLiteral("人员已离开，柜门已关闭"),
                          0.0, QStringLiteral("已完成"), QColor(0x8A, 0x97, 0xAB));
    }
    else
    {
        m_farRow->setData(QStringLiteral("确认无人后 %1 s 自动关柜")
                          .arg(number1(m_cfg->farSec)),
                          0.0, QStringLiteral("未触发"), QColor(0x8A, 0x97, 0xAB));
    }

    // 环境异常计时
    if (!t.envValid && !st.envKnown)
    {
        m_alarmTimerRow->setNeutral(QStringLiteral("等待 DHT11 数据"), QStringLiteral("未知"));
    }
    else if (st.envHigh)
    {
        const double elapsed = st.alarmElapsedMs / 1000.0;
        m_alarmTimerRow->setData(QStringLiteral("温度 %1 ℃ / 湿度 %2 %RH，已持续 %3 s / %4 s")
                                 .arg(t.tempC).arg(t.humi)
                                 .arg(number1(elapsed))
                                 .arg(number1(m_cfg->alarmSec)),
                                 m_cfg->alarmSec > 0.0 ? elapsed / m_cfg->alarmSec : 1.0,
                                 st.alarmActive ? QStringLiteral("报警") : QStringLiteral("计时中"),
                                 st.alarmActive ? red : amber);
    }
    else
    {
        m_alarmTimerRow->setData(QStringLiteral("温度 %1 ℃ / 湿度 %2 %RH，均在范围内")
                                 .arg(t.tempC).arg(t.humi),
                                 0.0, QStringLiteral("正常"), green);
    }
}

void MonitorPage::updateBanner()
{
    const LogicState &st = m_engine.state();

    QString bg, border, fg, dot;
    switch (st.modeLevel)
    {
    case 1:
        bg = QStringLiteral("#EAF7EF");
        border = QStringLiteral("#C9EBD8");
        fg = QStringLiteral("#15803D");
        dot = QStringLiteral("#16A34A");
        break;
    case 2:
        bg = QStringLiteral("#FFF7E6");
        border = QStringLiteral("#F6E3B4");
        fg = QStringLiteral("#B45309");
        dot = QStringLiteral("#D97706");
        break;
    case 3:
        bg = QStringLiteral("#FDECEC");
        border = QStringLiteral("#F6CFCF");
        fg = QStringLiteral("#B91C1C");
        dot = QStringLiteral("#DC2626");
        break;
    default:
        bg = QStringLiteral("#F4F7FC");
        border = QStringLiteral("#E4E9F2");
        fg = QStringLiteral("#45566E");
        dot = QStringLiteral("#8A97AB");
        break;
    }

    m_modeBar->setStyleSheet(QStringLiteral(
        "QFrame#ModeBar{background:%1;border:1px solid %2;border-radius:10px;}"
        "QLabel#ModeText{color:%3;font-size:15px;font-weight:600;background:transparent;}"
        "QLabel#ModeHint{color:%3;font-size:11px;background:transparent;}")
        .arg(bg, border, fg));

    QString text = st.modeText;
    if (text.isEmpty())
        text = QStringLiteral("等待数据");

    m_modeText->setText(QStringLiteral("●  %1").arg(text));
    m_modeText->setStyleSheet(QStringLiteral("color:%1;font-size:15px;font-weight:600;background:transparent;").arg(dot));
    m_modeHint->setText(st.modeHint.isEmpty() ? QStringLiteral("连接设备后开始判定") : st.modeHint);
}
