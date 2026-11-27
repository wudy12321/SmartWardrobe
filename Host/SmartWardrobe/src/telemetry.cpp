#include "telemetry.h"

#include <QRegularExpression>

bool TelemetryParser::parseLine(const QString &line, Telemetry *out)
{
    if (!out)
        return false;

    // 固定格式, 字段顺序与固件保持一致
    static const QRegularExpression re(
        QStringLiteral("^\\[t=(\\d+)ms\\]\\s+servo_cmd=(\\d+)deg\\s+fan=(ON|OFF)\\s+"
                       "dist=(?:(\\d+)\\.(\\d+)cm|INVALID)\\s+"
                       "temp=(-?\\d+|--)C\\s+humi=(\\d+|--)%RH\\s+"
                       "dht=(OK|ERROR|WAIT)\\s+alarm=(ON|OFF)\\s+buzzer=(ON|OFF)\\s*$"));

    const QString text = line.trimmed();
    QRegularExpressionMatch m = re.match(text);
    if (!m.hasMatch())
        return false;

    Telemetry t;
    t.deviceMs     = m.captured(1).toUInt();
    t.servoDeg     = m.captured(2).toInt();
    t.fanOn        = (m.captured(3) == QLatin1String("ON"));
    t.distValid    = !m.captured(5).isEmpty();
    if (t.distValid)
    {
        t.distCm = m.captured(4).toDouble() + m.captured(5).toDouble() / 10.0;
    }
    t.envValid     = (m.captured(7) != QLatin1String("--"));
    t.tempC        = t.envValid ? m.captured(6).toInt() : 0;
    t.humi         = t.envValid ? m.captured(7).toInt() : 0;
    t.dht          = m.captured(8);
    t.alarmOn      = (m.captured(9) == QLatin1String("ON"));
    t.buzzerOn     = (m.captured(10) == QLatin1String("ON"));
    t.raw          = text;

    *out = t;
    return true;
}

QString TelemetryParser::formatUptime(quint32 ms)
{
    const quint32 totalSec = ms / 1000U;
    const quint32 h = totalSec / 3600U;
    const quint32 m = (totalSec % 3600U) / 60U;
    const quint32 s = totalSec % 60U;

    return QStringLiteral("%1:%2:%3")
            .arg(h, 2, 10, QLatin1Char('0'))
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0'));
}
