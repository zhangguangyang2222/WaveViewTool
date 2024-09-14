#pragma once

#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTime>
#include <QLabel>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QComboBox>
#include <QThread>
#include <QByteArray>

#define ECG_SCALE(x) (9900 * x / 4096 - 1240)

class DeviceDriver : public QObject
{
    Q_OBJECT

public:
    DeviceDriver();
    ~DeviceDriver();

public slots:
    void openSerialPort();
    void closeSerialPort();
    void setPortName(QString portName);
    void onStartReceive();
    void onSetSaveStatus(int);
    void onSetEcgParam(int mixEcgData);

signals:
    void haveEcgDataInSerialPort(const QVector<short> data);
    void ecgStopGenerate();
    void updateBytes(int);

private slots:
    //void connectCom();
    void readData();

private:
    void writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData);
    void sendEcgLevel();

    QFile file;
    QTextStream in;
    QVector<short> m_ecgData;
    int maxValue = 0;
    QSerialPort* m_serialPort;
    bool isSerialOpen = false;
    QPushButton* m_connectButton;
    QPushButton* disconnectButton;
    QComboBox* m_comBox;
    
    bool m_headerChecked =false;
    QString m_portName;
    bool m_saveStatus = false;
    QThread* m_thread;

    int             m_level;
    int             m_ampParam;
    int             m_timerInterval;
    bool m_isSetEcgLevel = false;
    bool m_ecgWork = false;
    bool m_startHeaderChecked = false;
};

