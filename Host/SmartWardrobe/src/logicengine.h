#ifndef LOGICENGINE_H
#define LOGICENGINE_H

#include "telemetry.h"

// 上位机本地判定用的参数, 默认值与固件一致:
// door.c        NEAR_DISTANCE_CM 40 / FAR_DISTANCE_CM 60 / NEAR_TIME_MS 2000 / FAR_TIME_MS 5000
// environment.c TEMP_HIGH_THRESHOLD 28 / HUMI_HIGH_THRESHOLD 75 / ALARM_TIME_MS 6000
struct WardrobeConfig
{
    double tempHigh = 28.0;    // 温度上限, ℃
    int    humiHigh = 75;      // 湿度上限, %RH
    double alarmSec = 6.0;     // 异常持续多久报警, s
    int    nearCm   = 40;      // 靠近判定距离, cm
    int    farCm    = 60;      // 离开判定距离, cm
    double nearSec  = 2.0;     // 靠近确认时间, s
    double farSec   = 5.0;     // 离开延时关柜, s
};

enum class PersonGuess
{
    Unknown = 0,
    Present,
    Absent
};

// 一帧数据的本地逻辑推演结果, 只用于界面展示与倒计时, 实际动作以设备上报为准
struct LogicState
{
    PersonGuess person = PersonGuess::Unknown;

    bool   nearCounting = false;   // 正在做靠近计时
    double nearProgress = 0.0;     // 0..1
    int    nearRemainMs = 0;

    bool   farCounting  = false;   // 正在做离开计时
    int    farRemainMs  = 0;

    bool   envHigh      = false;
    bool   envKnown     = false;
    int    alarmElapsedMs = 0;
    int    alarmRemainMs  = 0;
    bool   alarmActive    = false;

    QString modeText;              // 状态条主文字
    QString modeHint;              // 状态条副文字
    int     modeLevel   = 0;       // 0 待机 1 使用 2 通风 3 报警
};

// 把固件里的"人靠近 2 秒开门 / 离开 5 秒关门 / 温湿度持续异常"重算一遍,
// 让上位机能够显示倒计时和判定依据
class LogicEngine
{
public:
    void setConfig(const WardrobeConfig &cfg);
    const WardrobeConfig &config() const { return m_cfg; }

    void reset();
    void update(const Telemetry &t, qint64 nowMs);

    const LogicState &state() const { return m_state; }

private:
    WardrobeConfig m_cfg;
    LogicState     m_state;

    bool    m_nearTiming = false;
    qint64  m_nearStart  = 0;
    bool    m_farTiming  = false;
    qint64  m_farStart   = 0;

    bool    m_alarmTiming = false;
    qint64  m_alarmStart  = 0;

    bool    m_envHigh = false;     // 保持上一次有效结论, 和固件的缓存值一致
    bool    m_envKnown = false;

    void recomputeMode(const Telemetry &t);
};

#endif // LOGICENGINE_H
