#ifndef LINECHART_H
#define LINECHART_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QPointF>

struct ChartSeries
{
    QString        name;
    QColor         color;
    QVector<QPointF> points;    // x = 秒(epoch), y = 数值
    bool           visible = true;
};

// 轻量折线图, 只用 QPainter 绘制, 不依赖 QtCharts
class LineChart : public QWidget
{
    Q_OBJECT
public:
    explicit LineChart(QWidget *parent = nullptr);

    void setYRange(double minValue, double maxValue);
    void setWindowSec(double seconds);              // <= 0 表示全部
    void setSeries(const QVector<ChartSeries> &series);
    void setThresholds(const QVector<double> &values);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<ChartSeries> m_series;
    QVector<double>      m_thresholds;
    double m_yMin      = 0.0;
    double m_yMax      = 100.0;
    double m_windowSec = 180.0;
};

#endif // LINECHART_H
