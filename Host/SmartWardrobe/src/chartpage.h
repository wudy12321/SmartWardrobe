#ifndef CHARTPAGE_H
#define CHARTPAGE_H

#include <QWidget>
#include <QVector>
#include "logicengine.h"
#include "telemetry.h"

class LineChart;
class QComboBox;
class QCheckBox;
class QLabel;
class QPushButton;

// 数据曲线页: 温湿度趋势 + 距离趋势
class ChartPage : public QWidget
{
    Q_OBJECT
public:
    explicit ChartPage(WardrobeConfig *cfg, QWidget *parent = nullptr);

    void applyConfig();

public slots:
    void onFrame(const Telemetry &t);
    void clearData();

private:
    struct Record
    {
        double  t = 0.0;
        bool    hasTemp = false;
        int     temp = 0;
        bool    hasHumi = false;
        int     humi = 0;
        bool    hasDist = false;
        double  dist = 0.0;
        int     servo = 0;
        bool    fan = false;
        bool    alarm = false;
        quint32 deviceMs = 0;
    };

    void rebuild();
    void updateLegend();
    void exportCsv();

    WardrobeConfig *m_cfg;
    QVector<Record> m_records;

    LineChart   *m_envChart;
    LineChart   *m_distChart;
    QLabel      *m_envLegend;
    QLabel      *m_distLegend;
    QComboBox   *m_windowBox;
    QCheckBox   *m_tempCheck;
    QCheckBox   *m_humiCheck;
    QCheckBox   *m_distCheck;
    QPushButton *m_pauseButton;

    bool m_paused = false;
};

#endif // CHARTPAGE_H
