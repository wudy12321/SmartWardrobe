#include "chartpage.h"

#include "linechart.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtMath>

namespace
{
const QColor kTempColor(0xE4, 0x57, 0x2E);
const QColor kHumiColor(0x2A, 0x9D, 0xD6);
const QColor kDistColor(0x7B, 0x61, 0xFF);

QString legendItem(const QColor &color, const QString &name, const QString &value)
{
    return QStringLiteral("<span style='color:%1'>●</span>&nbsp;%2&nbsp;<b>%3</b>")
            .arg(color.name(), name, value);
}
}

ChartPage::ChartPage(WardrobeConfig *cfg, QWidget *parent)
    : QWidget(parent)
    , m_cfg(cfg)
{
    // ---------------- 工具条 ----------------
    QLabel *windowLabel = new QLabel(QStringLiteral("时间窗口"), this);
    windowLabel->setObjectName(QStringLiteral("Hint"));

    m_windowBox = new QComboBox(this);
    m_windowBox->addItem(QStringLiteral("最近 1 分钟"), 60);
    m_windowBox->addItem(QStringLiteral("最近 3 分钟"), 180);
    m_windowBox->addItem(QStringLiteral("最近 10 分钟"), 600);
    m_windowBox->addItem(QStringLiteral("全部数据"), 0);
    m_windowBox->setCurrentIndex(1);
    m_windowBox->setFixedWidth(130);

    m_tempCheck = new QCheckBox(QStringLiteral("温度"), this);
    m_humiCheck = new QCheckBox(QStringLiteral("湿度"), this);
    m_distCheck = new QCheckBox(QStringLiteral("距离"), this);
    m_tempCheck->setChecked(true);
    m_humiCheck->setChecked(true);
    m_distCheck->setChecked(true);

    m_pauseButton = new QPushButton(QStringLiteral("暂停刷新"), this);
    m_pauseButton->setObjectName(QStringLiteral("Ghost"));
    m_pauseButton->setCheckable(true);

    QPushButton *clearButton = new QPushButton(QStringLiteral("清空"), this);
    clearButton->setObjectName(QStringLiteral("Ghost"));

    QPushButton *exportButton = new QPushButton(QStringLiteral("导出 CSV"), this);
    exportButton->setObjectName(QStringLiteral("Ghost"));

    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->setContentsMargins(2, 0, 2, 0);
    toolbar->setSpacing(10);
    toolbar->addWidget(windowLabel);
    toolbar->addWidget(m_windowBox);
    toolbar->addSpacing(8);
    toolbar->addWidget(m_tempCheck);
    toolbar->addWidget(m_humiCheck);
    toolbar->addWidget(m_distCheck);
    toolbar->addStretch(1);
    toolbar->addWidget(m_pauseButton);
    toolbar->addWidget(clearButton);
    toolbar->addWidget(exportButton);

    // ---------------- 温湿度图 ----------------
    QFrame *envCard = new QFrame(this);
    envCard->setObjectName(QStringLiteral("Card"));

    QLabel *envTitle = new QLabel(QStringLiteral("温湿度趋势"), envCard);
    envTitle->setObjectName(QStringLiteral("CardTitle"));

    m_envLegend = new QLabel(envCard);
    m_envLegend->setObjectName(QStringLiteral("Hint"));

    QHBoxLayout *envHead = new QHBoxLayout;
    envHead->setContentsMargins(0, 0, 0, 0);
    envHead->addWidget(envTitle);
    envHead->addStretch(1);
    envHead->addWidget(m_envLegend);

    m_envChart = new LineChart(envCard);
    m_envChart->setYRange(0.0, 100.0);
    m_envChart->setThresholds(QVector<double>() << cfg->tempHigh << cfg->humiHigh);

    QVBoxLayout *envBox = new QVBoxLayout(envCard);
    envBox->setContentsMargins(16, 12, 16, 10);
    envBox->setSpacing(6);
    envBox->addLayout(envHead);
    envBox->addWidget(m_envChart, 1);

    // ---------------- 距离图 ----------------
    QFrame *distCard = new QFrame(this);
    distCard->setObjectName(QStringLiteral("Card"));

    QLabel *distTitle = new QLabel(QStringLiteral("超声波测距趋势"), distCard);
    distTitle->setObjectName(QStringLiteral("CardTitle"));

    m_distLegend = new QLabel(distCard);
    m_distLegend->setObjectName(QStringLiteral("Hint"));

    QHBoxLayout *distHead = new QHBoxLayout;
    distHead->setContentsMargins(0, 0, 0, 0);
    distHead->addWidget(distTitle);
    distHead->addStretch(1);
    distHead->addWidget(m_distLegend);

    m_distChart = new LineChart(distCard);
    m_distChart->setYRange(0.0, 200.0);
    m_distChart->setThresholds(QVector<double>() << cfg->nearCm << cfg->farCm);

    QVBoxLayout *distBox = new QVBoxLayout(distCard);
    distBox->setContentsMargins(16, 12, 16, 10);
    distBox->setSpacing(6);
    distBox->addLayout(distHead);
    distBox->addWidget(m_distChart, 1);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);
    root->addLayout(toolbar);
    root->addWidget(envCard, 1);
    root->addWidget(distCard, 1);

    connect(m_windowBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { rebuild(); });
    connect(m_tempCheck, &QCheckBox::toggled, this, [this](bool) { rebuild(); });
    connect(m_humiCheck, &QCheckBox::toggled, this, [this](bool) { rebuild(); });
    connect(m_distCheck, &QCheckBox::toggled, this, [this](bool) { rebuild(); });
    connect(clearButton, &QPushButton::clicked, this, &ChartPage::clearData);
    connect(exportButton, &QPushButton::clicked, this, &ChartPage::exportCsv);
    connect(m_pauseButton, &QPushButton::toggled, this, [this](bool paused) {
        m_paused = paused;
        m_pauseButton->setText(paused ? QStringLiteral("继续刷新") : QStringLiteral("暂停刷新"));
    });

    updateLegend();
}

void ChartPage::applyConfig()
{
    m_envChart->setThresholds(QVector<double>() << m_cfg->tempHigh << m_cfg->humiHigh);
    m_distChart->setThresholds(QVector<double>() << m_cfg->nearCm << m_cfg->farCm);
    rebuild();
}

void ChartPage::onFrame(const Telemetry &t)
{
    if (m_paused)
        return;

    Record r;
    r.t = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    r.hasTemp = t.envValid;
    r.temp = t.tempC;
    r.hasHumi = t.envValid;
    r.humi = t.humi;
    r.hasDist = t.distValid;
    r.dist = t.distCm;
    r.servo = t.servoDeg;
    r.fan = t.fanOn;
    r.alarm = t.alarmOn;
    r.deviceMs = t.deviceMs;

    m_records.append(r);
    if (m_records.size() > 5000)
        m_records.remove(0, m_records.size() - 5000);

    rebuild();
}

void ChartPage::clearData()
{
    m_records.clear();
    rebuild();
}

void ChartPage::rebuild()
{
    const int windowSec = m_windowBox->currentData().toInt();

    QVector<ChartSeries> envSeries;
    ChartSeries tempSeries;
    tempSeries.name = QStringLiteral("温度");
    tempSeries.color = kTempColor;
    tempSeries.visible = m_tempCheck->isChecked();

    ChartSeries humiSeries;
    humiSeries.name = QStringLiteral("湿度");
    humiSeries.color = kHumiColor;
    humiSeries.visible = m_humiCheck->isChecked();

    ChartSeries distSeries;
    distSeries.name = QStringLiteral("距离");
    distSeries.color = kDistColor;
    distSeries.visible = m_distCheck->isChecked();

    double maxDist = 0.0;
    for (const Record &r : m_records)
    {
        if (r.hasTemp)
            tempSeries.points.append(QPointF(r.t, r.temp));
        if (r.hasHumi)
            humiSeries.points.append(QPointF(r.t, r.humi));
        if (r.hasDist)
        {
            distSeries.points.append(QPointF(r.t, r.dist));
            maxDist = qMax(maxDist, r.dist);
        }
    }

    envSeries << tempSeries << humiSeries;
    m_envChart->setWindowSec(windowSec);
    m_envChart->setSeries(envSeries);

    const double distMax = qMax(120.0, qCeil((maxDist + 20.0) / 50.0) * 50.0);
    m_distChart->setYRange(0.0, distMax);
    m_distChart->setWindowSec(windowSec);
    m_distChart->setSeries(QVector<ChartSeries>() << distSeries);

    updateLegend();
}

void ChartPage::updateLegend()
{
    const Record *last = m_records.isEmpty() ? nullptr : &m_records.last();

    if (!last)
    {
        m_envLegend->setText(QStringLiteral("暂无数据"));
        m_distLegend->setText(QStringLiteral("暂无数据"));
        return;
    }

    const QString tempText = last->hasTemp
            ? QStringLiteral("%1 ℃").arg(last->temp)
            : QStringLiteral("--");
    const QString humiText = last->hasHumi
            ? QStringLiteral("%1 %RH").arg(last->humi)
            : QStringLiteral("--");
    const QString distText = last->hasDist
            ? QStringLiteral("%1 cm").arg(QString::number(last->dist, 'f', 1))
            : QStringLiteral("--");

    m_envLegend->setText(legendItem(kTempColor, QStringLiteral("温度"), tempText)
                         + QStringLiteral("&nbsp;&nbsp;&nbsp;")
                         + legendItem(kHumiColor, QStringLiteral("湿度"), humiText));

    m_distLegend->setText(legendItem(kDistColor, QStringLiteral("距离"), distText));
}

void ChartPage::exportCsv()
{
    if (m_records.isEmpty())
    {
        QMessageBox::information(this, QStringLiteral("导出 CSV"),
                                 QStringLiteral("当前没有可导出的数据。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("导出 CSV"),
                QStringLiteral("wardrobe_%1.csv")
                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss"))),
                QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, QStringLiteral("导出 CSV"),
                             QStringLiteral("无法写入文件：%1").arg(path));
        return;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << QChar(0xFEFF);    // BOM, 方便 Excel 直接打开
    out << QStringLiteral("时间,温度(℃),湿度(%RH),距离(cm),舵机(°),风扇,报警,设备运行(ms)\n");

    for (const Record &r : m_records)
    {
        const QString time = QDateTime::fromMSecsSinceEpoch(qint64(r.t * 1000.0))
                                 .toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"));
        out << time << ',';
        out << (r.hasTemp ? QString::number(r.temp) : QString()) << ',';
        out << (r.hasHumi ? QString::number(r.humi) : QString()) << ',';
        out << (r.hasDist ? QString::number(r.dist, 'f', 1) : QString()) << ',';
        out << r.servo << ',';
        out << (r.fan ? QStringLiteral("ON") : QStringLiteral("OFF")) << ',';
        out << (r.alarm ? QStringLiteral("ON") : QStringLiteral("OFF")) << ',';
        out << r.deviceMs << '\n';
    }

    file.close();
    QMessageBox::information(this, QStringLiteral("导出 CSV"),
                             QStringLiteral("已导出 %1 条记录到：\n%2")
                             .arg(m_records.size()).arg(path));
}
