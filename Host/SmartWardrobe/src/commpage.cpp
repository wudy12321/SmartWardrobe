#include "commpage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSerialPortInfo>
#include <QStyle>
#include <QTextStream>
#include <QVBoxLayout>

namespace
{
QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("FieldLabel"));
    return label;
}

QWidget *statBlock(const QString &caption, QLabel **valueOut, QWidget *parent)
{
    QWidget *box = new QWidget(parent);

    QLabel *value = new QLabel(QStringLiteral("--"), box);
    value->setObjectName(QStringLiteral("StatValue"));

    QLabel *cap = new QLabel(caption, box);
    cap->setObjectName(QStringLiteral("StatCaption"));

    QVBoxLayout *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(1);
    layout->addWidget(value);
    layout->addWidget(cap);

    *valueOut = value;
    return box;
}
}

CommPage::CommPage(QWidget *parent)
    : QWidget(parent)
{
    // ---------------- 左侧: 串口参数 ----------------
    QFrame *portCard = new QFrame(this);
    portCard->setObjectName(QStringLiteral("Card"));
    portCard->setFixedWidth(340);

    QLabel *portTitle = new QLabel(QStringLiteral("串口连接"), portCard);
    portTitle->setObjectName(QStringLiteral("CardTitle"));

    m_portBox = new QComboBox(portCard);
    m_portBox->setMinimumWidth(150);
    m_portBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);

    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), portCard);
    refreshButton->setObjectName(QStringLiteral("Ghost"));
    refreshButton->setFixedWidth(64);

    QWidget *portRow = new QWidget(portCard);
    QHBoxLayout *portRowLayout = new QHBoxLayout(portRow);
    portRowLayout->setContentsMargins(0, 0, 0, 0);
    portRowLayout->setSpacing(8);
    portRowLayout->addWidget(m_portBox, 1);
    portRowLayout->addWidget(refreshButton);

    m_baudBox = new QComboBox(portCard);
    m_baudBox->setEditable(true);
    const QList<int> bauds = {9600, 19200, 38400, 57600, 115200, 230400};
    for (int b : bauds)
        m_baudBox->addItem(QString::number(b), b);
    m_baudBox->setCurrentText(QStringLiteral("115200"));

    m_openButton = new QPushButton(QStringLiteral("打开串口"), portCard);
    m_openButton->setObjectName(QStringLiteral("Primary"));
    m_openButton->setMinimumHeight(34);

    m_stateLabel = new QLabel(QStringLiteral("●  串口未打开"), portCard);
    m_stateLabel->setObjectName(QStringLiteral("StateOff"));

    QFormLayout *form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->addRow(fieldLabel(QStringLiteral("端口号"), portCard), portRow);
    form->addRow(fieldLabel(QStringLiteral("波特率"), portCard), m_baudBox);
    form->addRow(fieldLabel(QStringLiteral("数据位"), portCard), fieldLabel(QStringLiteral("8"), portCard));
    form->addRow(fieldLabel(QStringLiteral("校验位"), portCard), fieldLabel(QStringLiteral("无"), portCard));
    form->addRow(fieldLabel(QStringLiteral("停止位"), portCard), fieldLabel(QStringLiteral("1"), portCard));

    m_autoReconnect = new QCheckBox(QStringLiteral("断线后自动重连"), portCard);
    m_demoBox = new QCheckBox(QStringLiteral("演示模式（无硬件预览）"), portCard);

    QLabel *demoHint = new QLabel(
        QStringLiteral("按真实报文格式生成数据，用于没有开发板时预览界面。"), portCard);
    demoHint->setObjectName(QStringLiteral("Hint"));
    demoHint->setWordWrap(true);

    QLabel *protocolTitle = new QLabel(QStringLiteral("上报格式"), portCard);
    protocolTitle->setObjectName(QStringLiteral("CardTitle"));

    QFrame *protocolBox = new QFrame(portCard);
    protocolBox->setObjectName(QStringLiteral("Row"));

    QLabel *protocolText = new QLabel(protocolBox);
    protocolText->setObjectName(QStringLiteral("Mono"));
    protocolText->setTextFormat(Qt::PlainText);
    protocolText->setText(QStringLiteral(
        "[t=3220ms] servo_cmd=0deg fan=OFF\n"
        "dist=45.7cm temp=24C humi=47%RH\n"
        "dht=OK alarm=OFF buzzer=OFF"));
    protocolText->setWordWrap(true);

    QVBoxLayout *protocolLayout = new QVBoxLayout(protocolBox);
    protocolLayout->setContentsMargins(10, 8, 10, 8);
    protocolLayout->addWidget(protocolText);

    QLabel *protocolHint = new QLabel(
        QStringLiteral("每 2 秒一帧，以回车换行结束；无法解析的行计入异常帧。"), portCard);
    protocolHint->setObjectName(QStringLiteral("Hint"));
    protocolHint->setWordWrap(true);

    QFrame *divider = new QFrame(portCard);
    divider->setObjectName(QStringLiteral("Divider"));
    divider->setFixedHeight(1);

    QVBoxLayout *portBox = new QVBoxLayout(portCard);
    portBox->setContentsMargins(18, 16, 18, 16);
    portBox->setSpacing(10);
    portBox->addWidget(portTitle);
    portBox->addSpacing(2);
    portBox->addLayout(form);
    portBox->addSpacing(4);
    portBox->addWidget(m_openButton);
    portBox->addWidget(m_stateLabel);
    portBox->addWidget(divider);
    portBox->addWidget(m_autoReconnect);
    portBox->addWidget(m_demoBox);
    portBox->addWidget(demoHint);
    portBox->addSpacing(6);
    portBox->addWidget(protocolTitle);
    portBox->addWidget(protocolBox);
    portBox->addWidget(protocolHint);
    portBox->addStretch(1);

    // ---------------- 右侧: 统计与原始数据 ----------------
    QFrame *logCard = new QFrame(this);
    logCard->setObjectName(QStringLiteral("Card"));

    QLabel *logTitle = new QLabel(QStringLiteral("原始报文"), logCard);
    logTitle->setObjectName(QStringLiteral("CardTitle"));

    m_autoScroll = new QCheckBox(QStringLiteral("自动滚动"), logCard);
    m_autoScroll->setChecked(true);

    QHBoxLayout *logHead = new QHBoxLayout;
    logHead->setContentsMargins(0, 0, 0, 0);
    logHead->addWidget(logTitle);
    logHead->addStretch(1);
    logHead->addWidget(m_autoScroll);

    QFrame *statsBar = new QFrame(logCard);
    statsBar->setObjectName(QStringLiteral("StatsBar"));
    QHBoxLayout *statsLayout = new QHBoxLayout(statsBar);
    statsLayout->setContentsMargins(16, 10, 16, 10);
    statsLayout->setSpacing(18);
    statsLayout->addWidget(statBlock(QStringLiteral("接收帧数"), &m_framesValue, statsBar), 1);
    statsLayout->addWidget(statBlock(QStringLiteral("异常帧"), &m_badValue, statsBar), 1);
    statsLayout->addWidget(statBlock(QStringLiteral("接收字节"), &m_bytesValue, statsBar), 1);
    statsLayout->addWidget(statBlock(QStringLiteral("设备运行"), &m_uptimeValue, statsBar), 1);
    statsLayout->addWidget(statBlock(QStringLiteral("最后更新"), &m_lastValue, statsBar), 1);

    m_diagLabel = new QLabel(logCard);
    m_diagLabel->setObjectName(QStringLiteral("Hint"));
    m_diagLabel->setWordWrap(true);
    m_diagLabel->setText(QStringLiteral("串口未打开。打开后若一直没有数据，这里会给出排查提示。"));

    m_log = new QPlainTextEdit(logCard);
    m_log->setObjectName(QStringLiteral("Log"));
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(2000);
    m_log->setPlaceholderText(QStringLiteral("打开串口后，这里显示下位机上报的原始报文。"));

    QPushButton *clearButton = new QPushButton(QStringLiteral("清空"), logCard);
    clearButton->setObjectName(QStringLiteral("Ghost"));

    QPushButton *saveButton = new QPushButton(QStringLiteral("保存日志"), logCard);
    saveButton->setObjectName(QStringLiteral("Ghost"));

    QHBoxLayout *logBottom = new QHBoxLayout;
    logBottom->setContentsMargins(0, 0, 0, 0);
    logBottom->addStretch(1);
    logBottom->addWidget(clearButton);
    logBottom->addWidget(saveButton);

    QVBoxLayout *logBox = new QVBoxLayout(logCard);
    logBox->setContentsMargins(16, 14, 16, 14);
    logBox->setSpacing(10);
    logBox->addLayout(logHead);
    logBox->addWidget(statsBar);
    logBox->addWidget(m_diagLabel);
    logBox->addWidget(m_log, 1);
    logBox->addLayout(logBottom);

    QHBoxLayout *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);
    root->addWidget(portCard);
    root->addWidget(logCard, 1);

    connect(refreshButton, &QPushButton::clicked, this, &CommPage::refreshPorts);
    connect(m_openButton, &QPushButton::clicked, this, [this]() {
        if (m_openButton->text() == QStringLiteral("打开串口"))
            emit openRequested(portName(), baudRate());
        else
            emit closeRequested();
    });
    connect(m_demoBox, &QCheckBox::toggled, this, &CommPage::demoChanged);
    connect(clearButton, &QPushButton::clicked, m_log, &QPlainTextEdit::clear);
    connect(saveButton, &QPushButton::clicked, this, &CommPage::saveLog);

    refreshPorts();
}

// 让下拉框与服务端口保持一致(自动重连、命令行指定端口时用)
void CommPage::selectPort(const QString &port)
{
    const int index = m_portBox->findData(port);
    if (index >= 0)
        m_portBox->setCurrentIndex(index);
}

QString CommPage::portName() const
{
    return m_portBox->currentData().toString();
}

int CommPage::baudRate() const
{
    bool ok = false;
    const int baud = m_baudBox->currentText().toInt(&ok);
    return (ok && baud > 0) ? baud : 115200;
}

bool CommPage::autoReconnect() const
{
    return m_autoReconnect->isChecked();
}

void CommPage::refreshPorts()
{
    const QString keep = m_portBox->currentData().toString();

    m_portBox->clear();
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports)
    {
        const QString text = info.description().isEmpty()
                ? info.portName()
                : QStringLiteral("%1 · %2").arg(info.portName(), info.description());
        m_portBox->addItem(text, info.portName());
    }

    if (m_portBox->count() == 0)
    {
        m_portBox->addItem(QStringLiteral("未检测到串口"), QString());
        return;
    }

    const int index = m_portBox->findData(keep);
    if (index >= 0)
        m_portBox->setCurrentIndex(index);
}

void CommPage::setConnected(bool connected, const QString &message)
{
    m_openButton->setText(connected ? QStringLiteral("关闭串口") : QStringLiteral("打开串口"));
    m_openButton->setObjectName(connected ? QStringLiteral("Danger") : QStringLiteral("Primary"));
    m_openButton->style()->unpolish(m_openButton);
    m_openButton->style()->polish(m_openButton);

    m_portBox->setEnabled(!connected);
    m_baudBox->setEnabled(!connected);

    m_stateLabel->setText(QStringLiteral("●  %1").arg(message));
    m_stateLabel->setObjectName(connected ? QStringLiteral("StateOn") : QStringLiteral("StateOff"));
    m_stateLabel->style()->unpolish(m_stateLabel);
    m_stateLabel->style()->polish(m_stateLabel);

    if (connected)
        m_demoBox->setChecked(false);
}

void CommPage::setStats(int frames, int badFrames, const QString &uptime, const QString &lastTime)
{
    m_framesValue->setText(QString::number(frames));
    m_badValue->setText(QString::number(badFrames));
    m_uptimeValue->setText(uptime);
    m_lastValue->setText(lastTime);
}

void CommPage::setRxBytes(qint64 bytes)
{
    m_bytesValue->setText(QString::number(bytes));
}

void CommPage::setDiag(const QString &text, bool warn)
{
    m_diagLabel->setText(text);
    m_diagLabel->setStyleSheet(warn
        ? QStringLiteral("color:#B45309;")
        : QStringLiteral("color:#64748B;"));

    if (warn)
    {
        // 同时把提示写进日志, 方便截图和保存
        m_log->appendHtml(QStringLiteral(
            "<span style='color:#F0B060;font-family:Consolas,monospace;'>[提示] %1</span>")
            .arg(text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"))));
        if (m_autoScroll->isChecked())
        {
            QScrollBar *bar = m_log->verticalScrollBar();
            bar->setValue(bar->maximum());
        }
    }
}

void CommPage::appendLine(const QString &line, bool ok)
{
    const QString color = ok ? QStringLiteral("#C5D3E3") : QStringLiteral("#F08A8A");
    m_log->appendHtml(QStringLiteral("<span style='color:%1;font-family:Consolas,monospace;'>%2</span>")
                      .arg(color, line.toHtmlEscaped()));

    if (m_autoScroll->isChecked())
    {
        QScrollBar *bar = m_log->verticalScrollBar();
        bar->setValue(bar->maximum());
    }
}

void CommPage::setDemoChecked(bool on)
{
    m_demoBox->setChecked(on);
}

void CommPage::saveLog()
{
    const QString text = m_log->toPlainText();
    if (text.isEmpty())
    {
        QMessageBox::information(this, QStringLiteral("保存日志"),
                                 QStringLiteral("当前没有日志内容。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
                this, QStringLiteral("保存日志"),
                QStringLiteral("uart_%1.log")
                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss"))),
                QStringLiteral("日志文件 (*.log *.txt)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, QStringLiteral("保存日志"),
                             QStringLiteral("无法写入文件：%1").arg(path));
        return;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << text;
    file.close();

    QMessageBox::information(this, QStringLiteral("保存日志"),
                             QStringLiteral("日志已保存到：\n%1").arg(path));
}
