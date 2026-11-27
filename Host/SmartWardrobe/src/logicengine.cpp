#include "logicengine.h"

#include <QtGlobal>

void LogicEngine::setConfig(const WardrobeConfig &cfg)
{
    m_cfg = cfg;
}

void LogicEngine::reset()
{
    m_state = LogicState();
    m_nearTiming = false;
    m_farTiming  = false;
    m_nearStart  = 0;
    m_farStart   = 0;
    m_alarmTiming = false;
    m_alarmStart  = 0;
    m_envHigh  = false;
    m_envKnown = false;
}

void LogicEngine::update(const Telemetry &t, qint64 nowMs)
{
    // ---------- 人员判定: 40cm 内开始计时, 2s 确认有人; 60cm 外开始计时, 5s 确认无人 ----------
    // 无效距离按"很远"处理, 和固件返回 999cm 的做法一致
    const double dist = t.distValid ? t.distCm : 9999.0;
    const int nearMs  = qRound(m_cfg.nearSec * 1000.0);
    const int farMs   = qRound(m_cfg.farSec * 1000.0);

    if (dist < m_cfg.nearCm)
    {
        m_farTiming = false;

        if (!m_nearTiming)
        {
            m_nearTiming = true;
            m_nearStart  = nowMs;
        }
        else if ((nowMs - m_nearStart) >= nearMs)
        {
            m_state.person = PersonGuess::Present;
        }
    }
    else if (dist > m_cfg.farCm)
    {
        m_nearTiming = false;

        if (!m_farTiming)
        {
            m_farTiming = true;
            m_farStart  = nowMs;
        }
        else if ((nowMs - m_farStart) >= farMs)
        {
            m_state.person = PersonGuess::Absent;
        }
    }
    else
    {
        // 40~60cm 之间是回差区, 两种计时都清掉, 保持原状态
        m_nearTiming = false;
        m_farTiming  = false;
    }

    m_state.nearCounting = m_nearTiming;
    m_state.nearProgress = 0.0;
    m_state.nearRemainMs = 0;
    if (m_nearTiming)
    {
        const qint64 elapsed = qBound<qint64>(0, nowMs - m_nearStart, nearMs);
        m_state.nearProgress = nearMs > 0 ? double(elapsed) / double(nearMs) : 0.0;
        m_state.nearRemainMs = int(nearMs - elapsed);
    }

    m_state.farCounting = m_farTiming;
    m_state.farRemainMs = 0;
    if (m_farTiming)
    {
        const qint64 elapsed = qBound<qint64>(0, nowMs - m_farStart, farMs);
        m_state.farRemainMs = int(farMs - elapsed);
    }

    // ---------- 环境判定: 任一路超限即异常, 异常持续 6s 报警 ----------
    if (t.envValid)
    {
        m_envKnown = true;
        m_envHigh  = (double(t.tempC) >= m_cfg.tempHigh) || (t.humi >= m_cfg.humiHigh);
    }
    m_state.envKnown = m_envKnown;
    m_state.envHigh  = m_envHigh;

    const int alarmMs = qRound(m_cfg.alarmSec * 1000.0);
    if (m_envHigh)
    {
        if (!m_alarmTiming)
        {
            m_alarmTiming = true;
            m_alarmStart  = nowMs;
        }

        const qint64 elapsed = qMax<qint64>(0, nowMs - m_alarmStart);
        m_state.alarmElapsedMs = int(qMin<qint64>(elapsed, alarmMs));
        m_state.alarmRemainMs  = int(qMax<qint64>(0, alarmMs - elapsed));
        m_state.alarmActive    = (elapsed >= alarmMs) || t.alarmOn;
    }
    else
    {
        m_alarmTiming = false;
        m_state.alarmElapsedMs = 0;
        m_state.alarmRemainMs  = 0;
        m_state.alarmActive    = false;
    }

    recomputeMode(t);
}

void LogicEngine::recomputeMode(const Telemetry &t)
{
    const bool present = (m_state.person == PersonGuess::Present);

    if (m_state.alarmActive)
    {
        m_state.modeLevel = 3;
        m_state.modeText  = QStringLiteral("报警中 · 环境持续超限");
        m_state.modeHint  = QStringLiteral("蜂鸣器间歇鸣叫, 环境恢复后自动停止");
    }
    else if (m_state.envHigh && present)
    {
        m_state.modeLevel = 2;
        m_state.modeText  = QStringLiteral("使用中 · 通风降温");
        m_state.modeHint  = QStringLiteral("人员在场且环境超限, 柜门、照明、风扇同时工作");
    }
    else if (m_state.envHigh)
    {
        m_state.modeLevel = 2;
        m_state.modeText  = QStringLiteral("通风模式 · 柜门开启");
        m_state.modeHint  = QStringLiteral("温湿度超限自动开柜通风, 照明保持关闭");
    }
    else if (present && m_state.farCounting)
    {
        m_state.modeLevel = 1;
        m_state.modeText  = QStringLiteral("延时关柜中");
        m_state.modeHint  = QStringLiteral("人员已离开, %1 秒后自动关闭柜门")
                            .arg(QString::number(m_state.farRemainMs / 1000.0, 'f', 1));
    }
    else if (present)
    {
        m_state.modeLevel = 1;
        m_state.modeText  = QStringLiteral("使用中 · 柜门开启");
        m_state.modeHint  = QStringLiteral("已确认有人靠近, 柜门与照明打开");
    }
    else if (t.servoDeg > 90 || t.fanOn)
    {
        m_state.modeLevel = 2;
        m_state.modeText  = QStringLiteral("柜门开启");
        m_state.modeHint  = QStringLiteral("柜门处于打开状态");
    }
    else
    {
        m_state.modeLevel = 0;
        m_state.modeText  = QStringLiteral("待机 · 柜门关闭");
        m_state.modeHint  = QStringLiteral("等待人员靠近, 距离小于 %1 cm 持续 %2 秒自动开门")
                            .arg(m_cfg.nearCm)
                            .arg(QString::number(m_cfg.nearSec, 'f', 1));
    }
}
