#ifndef MONITORPAGE_H
#define MONITORPAGE_H

#include <QWidget>
#include "logicengine.h"
#include "telemetry.h"

class QFrame;
class QLabel;
class QTimer;
class MetricCard;
class StateRow;
class TimerRow;

// 实时监控页: 四个指标卡 + 执行机构 + 自动控制逻辑 + 最新数据帧
class MonitorPage : public QWidget
{
    Q_OBJECT
public:
    explicit MonitorPage(WardrobeConfig *cfg, QWidget *parent = nullptr);

    void applyConfig();
    void reset();

public slots:
    void onFrame(const Telemetry &t);

private:
    void updateCards(const Telemetry &t);
    void updateActuators(const Telemetry &t);
    void updateTimers(const Telemetry &t);
    void updateBanner();

    WardrobeConfig *m_cfg;

    MetricCard *m_tempCard;
    MetricCard *m_humiCard;
    MetricCard *m_distCard;
    MetricCard *m_personCard;

    StateRow *m_doorRow;
    StateRow *m_fanRow;
    StateRow *m_lightRow;
    StateRow *m_alarmRow;
    StateRow *m_buzzerRow;

    TimerRow *m_nearRow;
    TimerRow *m_farRow;
    TimerRow *m_alarmTimerRow;

    QFrame *m_modeBar;
    QLabel *m_modeText;
    QLabel *m_modeHint;

    QLabel *m_rawLine;
    QLabel *m_uptime;
    QLabel *m_updated;

    LogicEngine m_engine;
    Telemetry   m_last;
    bool        m_hasData = false;
    qint64      m_lastFrameMs = 0;
    QTimer     *m_clock = nullptr;
};

#endif // MONITORPAGE_H
