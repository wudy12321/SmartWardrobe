#ifndef COMMPAGE_H
#define COMMPAGE_H

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// 通信设置页: 串口参数、连接状态、原始报文
class CommPage : public QWidget
{
    Q_OBJECT
public:
    explicit CommPage(QWidget *parent = nullptr);

    void setConnected(bool connected, const QString &message);
    void setStats(int frames, int badFrames, const QString &uptime, const QString &lastTime);
    void setRxBytes(qint64 bytes);
    void setDiag(const QString &text, bool warn);
    void appendLine(const QString &line, bool ok);
    void setDemoChecked(bool on);

    void selectPort(const QString &port);
    QString portName() const;
    int baudRate() const;
    bool autoReconnect() const;

signals:
    void openRequested(const QString &port, int baud);
    void closeRequested();
    void demoChanged(bool on);

public slots:
    void refreshPorts();

private:
    void saveLog();

    QComboBox      *m_portBox;
    QComboBox      *m_baudBox;
    QPushButton    *m_openButton;
    QLabel         *m_stateLabel;
    QCheckBox      *m_autoReconnect;
    QCheckBox      *m_demoBox;
    QPlainTextEdit *m_log;
    QCheckBox      *m_autoScroll;

    QLabel *m_framesValue;
    QLabel *m_badValue;
    QLabel *m_bytesValue;
    QLabel *m_uptimeValue;
    QLabel *m_lastValue;
    QLabel *m_diagLabel;
};

#endif // COMMPAGE_H
