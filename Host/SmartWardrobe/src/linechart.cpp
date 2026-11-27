#include "linechart.h"

#include <QDateTime>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QtGlobal>
#include <cmath>

namespace
{
// 把坐标轴分成 4 段左右, 取 1/2/2.5/5/10 这类好看的刻度步长
double niceStep(double range)
{
    const double raw = range / 4.0;
    if (raw <= 0.0)
        return 1.0;

    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    const double norm = raw / mag;

    double factor = 10.0;
    if (norm <= 1.0)
        factor = 1.0;
    else if (norm <= 2.0)
        factor = 2.0;
    else if (norm <= 2.5)
        factor = 2.5;
    else if (norm <= 5.0)
        factor = 5.0;

    return factor * mag;
}
}

LineChart::LineChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(160);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void LineChart::setYRange(double minValue, double maxValue)
{
    m_yMin = minValue;
    m_yMax = (maxValue > minValue) ? maxValue : (minValue + 1.0);
    update();
}

void LineChart::setWindowSec(double seconds)
{
    m_windowSec = seconds;
    update();
}

void LineChart::setSeries(const QVector<ChartSeries> &series)
{
    m_series = series;
    update();
}

void LineChart::setThresholds(const QVector<double> &values)
{
    m_thresholds = values;
    update();
}

void LineChart::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF plot = QRectF(rect()).adjusted(52, 10, -16, -26);
    if (plot.width() < 30 || plot.height() < 30)
        return;

    // ---- X 轴范围: 数据不足一个窗口时按实际跨度显示 ----
    double xMax = 0.0;
    double xFirst = 0.0;
    bool hasData = false;

    for (const ChartSeries &s : m_series)
    {
        for (const QPointF &pt : s.points)
        {
            if (!hasData)
            {
                xFirst = pt.x();
                xMax = pt.x();
                hasData = true;
            }
            else
            {
                xFirst = qMin(xFirst, pt.x());
                xMax = qMax(xMax, pt.x());
            }
        }
    }

    double xMin = xFirst;
    if (hasData && m_windowSec > 0.0)
        xMin = qMax(xFirst, xMax - m_windowSec);

    double xSpan = xMax - xMin;
    if (xSpan < 2.0)
    {
        xMin = xMax - 30.0;
        xSpan = 30.0;
    }

    // ---- 网格 ----
    p.setPen(QPen(QColor(0xEE, 0xF2, 0xF8), 1.0));
    for (int i = 0; i <= 4; ++i)
    {
        const double y = plot.top() + plot.height() * i / 4.0;
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }
    for (int i = 0; i <= 4; ++i)
    {
        const double x = plot.left() + plot.width() * i / 4.0;
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
    }

    // ---- 刻度字体 ----
    QFont f = font();
    f.setPointSizeF(qMax(7.5, f.pointSizeF() - 1.0));
    p.setFont(f);

    // ---- Y 轴: 取整刻度 ----
    const double step = niceStep(m_yMax - m_yMin);
    const bool decimal = (step < 1.0);
    for (double value = m_yMin; value <= m_yMax + 1e-9; value += step)
    {
        const double y = plot.bottom()
                         - (value - m_yMin) / (m_yMax - m_yMin) * plot.height();
        p.setPen(QColor(0x8A, 0x97, 0xAB));
        p.drawText(QRectF(0, y - 8, plot.left() - 12, 16),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(value, 'f', decimal ? 1 : 0));
    }

    // ---- X 轴: 时间刻度, 首尾标签贴边不越界 ----
    for (int i = 0; i <= 4; ++i)
    {
        const double x = plot.left() + plot.width() * i / 4.0;
        QString text = QStringLiteral("--:--:--");
        if (hasData)
        {
            const double sec = xMin + xSpan * i / 4.0;
            text = QDateTime::fromMSecsSinceEpoch(qint64(sec * 1000.0))
                       .toLocalTime().toString(QStringLiteral("hh:mm:ss"));
        }

        QRectF box(x - 34, plot.bottom() + 6, 68, 16);
        if (box.right() > width() - 4)
            box.moveRight(width() - 4);
        if (box.left() < 4)
            box.moveLeft(4);

        p.setPen(QColor(0x9A, 0xA6, 0xB8));
        p.drawText(box, Qt::AlignHCenter | Qt::AlignTop, text);
    }

    // ---- 阈值线 ----
    p.save();
    p.setClipRect(plot);
    for (double th : m_thresholds)
    {
        if (th < m_yMin || th > m_yMax)
            continue;

        const double y = plot.bottom() - (th - m_yMin) / (m_yMax - m_yMin) * plot.height();

        p.setPen(QPen(QColor(0xDC, 0x26, 0x26, 140), 1.0, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        p.setPen(QColor(0xD0, 0x4A, 0x4A));
        p.drawText(QRectF(plot.left() + 8, y - 16, 60, 14),
                   Qt::AlignLeft | Qt::AlignBottom,
                   QStringLiteral("阈值 %1").arg(th, 0, 'f', decimal ? 1 : 0));
    }
    p.restore();

    // ---- 曲线 ----
    p.save();
    p.setClipRect(plot);
    for (const ChartSeries &s : m_series)
    {
        if (!s.visible || s.points.size() < 2)
            continue;

        QPainterPath path;
        bool started = false;
        for (const QPointF &pt : s.points)
        {
            const double x = plot.left() + (pt.x() - xMin) / xSpan * plot.width();
            const double y = plot.bottom()
                             - (pt.y() - m_yMin) / (m_yMax - m_yMin) * plot.height();
            if (!started)
            {
                path.moveTo(x, y);
                started = true;
            }
            else
            {
                path.lineTo(x, y);
            }
        }

        QPen pen(s.color, 2.0);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }
    p.restore();

    // ---- 边框 ----
    p.setPen(QPen(QColor(0xE7, 0xEC, 0xF4), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRect(plot);

    if (!hasData)
    {
        p.setPen(QColor(0xA8, 0xB4, 0xC6));
        p.drawText(plot, Qt::AlignCenter, QStringLiteral("等待数据…"));
    }
}
