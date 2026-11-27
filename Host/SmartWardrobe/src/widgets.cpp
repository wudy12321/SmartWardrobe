#include "widgets.h"

#include <QLabel>
#include <QPainter>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>

// ---------------------------------------------------------------- StatusDot

StatusDot::StatusDot(QWidget *parent)
    : QWidget(parent)
    , m_color(0xC7, 0xD0, 0xDD)
    , m_diameter(10)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(m_diameter, m_diameter);
}

void StatusDot::setColor(const QColor &color)
{
    if (m_color == color)
        return;
    m_color = color;
    update();
}

void StatusDot::setDiameter(int d)
{
    m_diameter = d;
    setFixedSize(d, d);
    update();
}

QSize StatusDot::sizeHint() const
{
    return QSize(m_diameter, m_diameter);
}

void StatusDot::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor glow = m_color;
    glow.setAlpha(48);
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(rect().adjusted(0, 0, -1, -1));

    p.setBrush(m_color);
    p.drawEllipse(rect().adjusted(2, 2, -3, -3));
}

// --------------------------------------------------------------- MetricCard

MetricCard::MetricCard(const QString &title, const QString &unit, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Card"));
    setMinimumHeight(112);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_title = new QLabel(title, this);
    m_title->setObjectName(QStringLiteral("MetricTitle"));

    m_badge = new QLabel(this);
    m_badge->setObjectName(QStringLiteral("Badge"));
    m_badge->setAlignment(Qt::AlignCenter);
    m_badge->hide();

    m_value = new QLabel(QStringLiteral("--"), this);
    m_value->setObjectName(QStringLiteral("MetricValue"));

    m_unit = new QLabel(unit, this);
    m_unit->setObjectName(QStringLiteral("MetricUnit"));

    m_sub = new QLabel(this);
    m_sub->setObjectName(QStringLiteral("MetricSub"));

    QHBoxLayout *top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(6);
    top->addWidget(m_title);
    top->addStretch(1);
    top->addWidget(m_badge);

    QHBoxLayout *mid = new QHBoxLayout;
    mid->setContentsMargins(0, 0, 0, 0);
    mid->setSpacing(6);
    mid->addWidget(m_value, 0, Qt::AlignBottom);
    mid->addWidget(m_unit, 0, Qt::AlignBottom);
    mid->addStretch(1);

    QVBoxLayout *box = new QVBoxLayout(this);
    box->setContentsMargins(18, 14, 18, 14);
    box->setSpacing(2);
    box->addLayout(top);
    box->addLayout(mid);
    box->addWidget(m_sub);
}

void MetricCard::setValue(const QString &value)
{
    m_value->setText(value);
}

void MetricCard::setBadge(const QString &text, const QColor &color)
{
    if (text.isEmpty())
    {
        m_badge->hide();
        return;
    }

    QColor bg = color;
    bg.setAlpha(30);

    m_badge->setStyleSheet(QStringLiteral(
        "QLabel#Badge{background:rgba(%1,%2,%3,%4);color:%5;"
        "border-radius:9px;padding:2px 9px;font-size:11px;}")
        .arg(bg.red()).arg(bg.green()).arg(bg.blue()).arg(bg.alpha())
        .arg(color.name()));
    m_badge->setText(text);
    m_badge->show();
}

void MetricCard::setSub(const QString &text, const QColor &color)
{
    m_sub->setText(text);
    m_sub->setStyleSheet(color.isValid()
                         ? QStringLiteral("color:%1;").arg(color.name())
                         : QString());
}

// ---------------------------------------------------------------- StateRow

StateRow::StateRow(const QString &name, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Row"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    setMinimumHeight(40);
    setMaximumHeight(64);

    m_dot = new StatusDot(this);
    m_name = new QLabel(name, this);
    m_name->setObjectName(QStringLiteral("RowName"));

    m_value = new QLabel(QStringLiteral("--"), this);
    m_value->setObjectName(QStringLiteral("RowValue"));
    m_value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QHBoxLayout *box = new QHBoxLayout(this);
    box->setContentsMargins(12, 8, 12, 8);
    box->setSpacing(10);
    box->addWidget(m_dot, 0, Qt::AlignVCenter);
    box->addWidget(m_name);
    box->addStretch(1);
    box->addWidget(m_value);
}

void StateRow::setState(bool on, const QString &onText, const QString &offText, const QColor &onColor)
{
    m_dot->setColor(on ? onColor : QColor(0xC2, 0xCB, 0xD8));
    m_value->setText(on ? onText : offText);
    m_value->setStyleSheet(QStringLiteral("color:%1;")
                           .arg(on ? onColor.darker(115).name() : QStringLiteral("#7C8AA0")));
}

void StateRow::setNeutral(const QString &text)
{
    m_dot->setColor(QColor(0xC2, 0xCB, 0xD8));
    m_value->setText(text);
    m_value->setStyleSheet(QStringLiteral("color:#7C8AA0;"));
}

// ---------------------------------------------------------------- TimerRow

TimerRow::TimerRow(const QString &title, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("Row"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    setMinimumHeight(66);
    setMaximumHeight(96);

    m_title = new QLabel(title, this);
    m_title->setObjectName(QStringLiteral("RowName"));

    m_tag = new QLabel(this);
    m_tag->setObjectName(QStringLiteral("Tag"));
    m_tag->setAlignment(Qt::AlignCenter);

    m_desc = new QLabel(this);
    m_desc->setObjectName(QStringLiteral("Hint"));

    m_bar = new QProgressBar(this);
    m_bar->setRange(0, 1000);
    m_bar->setValue(0);
    m_bar->setTextVisible(false);
    m_bar->setFixedHeight(6);

    QHBoxLayout *top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(8);
    top->addWidget(m_title);
    top->addStretch(1);
    top->addWidget(m_tag);

    QVBoxLayout *box = new QVBoxLayout(this);
    box->setContentsMargins(12, 9, 12, 10);
    box->setSpacing(5);
    box->addLayout(top);
    box->addWidget(m_desc);
    box->addWidget(m_bar);
}

void TimerRow::setData(const QString &desc, double progress, const QString &tag, const QColor &tagColor)
{
    m_desc->setText(desc);
    m_bar->setValue(int(qBound(0.0, progress, 1.0) * 1000));
    m_bar->setStyleSheet(QStringLiteral(
        "QProgressBar::chunk{background:%1;border-radius:3px;}").arg(tagColor.name()));

    QColor bg = tagColor;
    bg.setAlpha(30);
    m_tag->setStyleSheet(QStringLiteral(
        "QLabel#Tag{background:rgba(%1,%2,%3,%4);color:%5;"
        "border-radius:8px;padding:1px 8px;font-size:11px;}")
        .arg(bg.red()).arg(bg.green()).arg(bg.blue()).arg(bg.alpha())
        .arg(tagColor.name()));
    m_tag->setText(tag);
}

void TimerRow::setNeutral(const QString &desc, const QString &tag)
{
    setData(desc, 0.0, tag, QColor(0x8A, 0x97, 0xAB));
}
