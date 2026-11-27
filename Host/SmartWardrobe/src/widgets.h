#ifndef WIDGETS_H
#define WIDGETS_H

#include <QFrame>
#include <QColor>

class QLabel;
class QProgressBar;

// 圆点状态灯
class StatusDot : public QWidget
{
    Q_OBJECT
public:
    explicit StatusDot(QWidget *parent = nullptr);

    void setColor(const QColor &color);
    void setDiameter(int d);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_color;
    int    m_diameter;
};

// 指标卡: 标题 + 徽标 + 大号数值 + 说明
class MetricCard : public QFrame
{
    Q_OBJECT
public:
    explicit MetricCard(const QString &title, const QString &unit, QWidget *parent = nullptr);

    void setValue(const QString &value);
    void setBadge(const QString &text, const QColor &color);
    void setSub(const QString &text, const QColor &color = QColor());

private:
    QLabel *m_title;
    QLabel *m_badge;
    QLabel *m_value;
    QLabel *m_unit;
    QLabel *m_sub;
};

// 执行机构行: 灯 + 名称 + 状态值
class StateRow : public QFrame
{
    Q_OBJECT
public:
    explicit StateRow(const QString &name, QWidget *parent = nullptr);

    void setState(bool on,
                  const QString &onText,
                  const QString &offText,
                  const QColor &onColor = QColor(0x16, 0xA3, 0x4A));
    void setNeutral(const QString &text);

private:
    StatusDot *m_dot;
    QLabel    *m_name;
    QLabel    *m_value;
};

// 计时行: 名称 + 标签 + 进度条 + 说明
class TimerRow : public QFrame
{
    Q_OBJECT
public:
    explicit TimerRow(const QString &title, QWidget *parent = nullptr);

    void setData(const QString &desc,
                 double progress,
                 const QString &tag,
                 const QColor &tagColor);
    void setNeutral(const QString &desc, const QString &tag);

private:
    QLabel       *m_title;
    QLabel       *m_tag;
    QLabel       *m_desc;
    QProgressBar *m_bar;
};

#endif // WIDGETS_H
