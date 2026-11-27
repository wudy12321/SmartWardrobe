#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <QString>
#include <QMetaType>

// 一帧下位机上报数据
// 对应固件 App_PrintStatus() 的输出:
// [t=3220ms] servo_cmd=0deg fan=OFF dist=45.7cm temp=24C humi=47%RH dht=OK alarm=OFF buzzer=OFF
struct Telemetry
{
    quint32 deviceMs   = 0;        // 设备上电后的毫秒数
    int     servoDeg   = 0;        // 舵机命令角度: 0 关 / 180 开
    bool    fanOn      = false;    // 风扇
    bool    distValid  = false;    // 本帧距离是否有效
    double  distCm     = 0.0;      // 距离, cm
    bool    envValid   = false;    // 温湿度是否有效
    int     tempC      = 0;        // 温度, ℃
    int     humi       = 0;        // 湿度, %RH
    QString dht;                   // DHT11 状态: OK / ERROR / WAIT
    bool    alarmOn    = false;    // 报警
    bool    buzzerOn   = false;    // 蜂鸣器此刻是否在响
    QString raw;                   // 原始报文
};

namespace TelemetryParser
{
// 解析一行报文, 成功返回 true 并填充 out
bool parseLine(const QString &line, Telemetry *out);

// 毫秒数 -> 时:分:秒
QString formatUptime(quint32 ms);
}

Q_DECLARE_METATYPE(Telemetry)

#endif // TELEMETRY_H
