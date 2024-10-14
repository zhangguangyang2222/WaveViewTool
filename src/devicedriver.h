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

//************校验宏定义************
#define CHECK_SET_ECG_LEVEL_REPLY(rcvdata, setLevelCmd, m_level) \
    (rcvdata.size() == 12 && \
     rcvdata.at(0) == 0x0a && \
     rcvdata.at(1) == 0x06 && \
     rcvdata.at(2) == 0x07 && \
     rcvdata.at(3) == setLevelCmd[3] && \
     rcvdata.at(4) == m_level && \
          static_cast<unsigned char>(rcvdata.at(10)) == \
        ((static_cast<unsigned char>(rcvdata.at(0)) + \
          static_cast<unsigned char>(rcvdata.at(1)) + \
          static_cast<unsigned char>(rcvdata.at(2)) + \
          static_cast<unsigned char>(rcvdata.at(3)) + \
          static_cast<unsigned char>(rcvdata.at(4)) + \
          static_cast<unsigned char>(rcvdata.at(5)) + \
          static_cast<unsigned char>(rcvdata.at(6)) + \
          static_cast<unsigned char>(rcvdata.at(7)) + \
          static_cast<unsigned char>(rcvdata.at(8)) + \
          static_cast<unsigned char>(rcvdata.at(9))) & 0xff) && \
                                     rcvdata.at(11) == 0x0f)

#define CHECK_NOTICE_CAPTURE_IMAGE_REPLY(rcvdata) \
    (rcvdata.size() == 10 && \
     rcvdata.at(0) == 0x0a && \
     rcvdata.at(1) == 0x07 && \
     rcvdata.at(2) == 0x05 && \
        static_cast<unsigned char>(rcvdata.at(8)) == \
      ((static_cast<unsigned char>(rcvdata.at(0)) + \
        static_cast<unsigned char>(rcvdata.at(1)) + \
        static_cast<unsigned char>(rcvdata.at(2)) + \
        static_cast<unsigned char>(rcvdata.at(3)) + \
        static_cast<unsigned char>(rcvdata.at(4)) + \
        static_cast<unsigned char>(rcvdata.at(5)) + \
        static_cast<unsigned char>(rcvdata.at(6)) + \
        static_cast<unsigned char>(rcvdata.at(7))) & 0xff) && \
                                  rcvdata.at(9) == 0x0f) 

#define CHECK_REQUEST_ECG_DATA_REPLY(rcvdata) \
    (rcvdata.size() == 6 && \
     rcvdata.at(0) == 0x0a && \
     rcvdata.at(1) == 0x08 && \
     rcvdata.at(2) == 0x01 && \
     rcvdata.at(3) == 0x01 && \
     rcvdata.at(4) == 0x14 && \
     rcvdata.at(5) == 0x0f)

#define CHECK_VERIFY_ECG_DATA_REPLY(rcvdata) \
    (rcvdata.size() == 11 && \
     rcvdata.at(0) == 0x0a && \
     rcvdata.at(1) == 0x07 && \
     rcvdata.at(2) == 0x06 && \
          static_cast<unsigned char>(rcvdata.at(9)) == \
        ((static_cast<unsigned char>(rcvdata.at(0)) + \
          static_cast<unsigned char>(rcvdata.at(1)) + \
          static_cast<unsigned char>(rcvdata.at(2)) + \
          static_cast<unsigned char>(rcvdata.at(3)) + \
          static_cast<unsigned char>(rcvdata.at(4)) + \
          static_cast<unsigned char>(rcvdata.at(5)) + \
          static_cast<unsigned char>(rcvdata.at(6)) + \
          static_cast<unsigned char>(rcvdata.at(7)) + \
          static_cast<unsigned char>(rcvdata.at(8))) & 0xff) && \
     rcvdata.at(10) == 0x0f)

#define CHECK_ECG_DATA(rcvdata) \
    (rcvdata.size() == 16 && \
     rcvdata.at(0) == 'E' && \
     rcvdata.at(1) == 'C' && \
     rcvdata.at(2) == 'G')

class DeviceDriver : public QObject
{
    Q_OBJECT

    enum ECG_WORK_MODE
    {
        NONE_MODE,
        VERIFY_ECG_DATA_MODE,
        REQUEST_ECG_DATA_MODE,
        SET_ECG_PARAM_MODE
    };
public:
    DeviceDriver();
    ~DeviceDriver();

public slots:
    void openSerialPort();
    void closeSerialPort();
    void setPortName(QString portName);
    void onStartReceive();
    void onStopReceive();
    void onSetSaveStatus(int);
    void onSetEcgParam(int mixEcgData);
    void onVerifyEcg();

signals:
    void haveEcgDataInSerialPort(const QVector<short> data);
    void updateBytes(int);
    void verifyEcgStatus(bool);

private slots:
    //void connectCom();
    void readData();

private:
    void writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData);
    void sendEcgLevel();
    void resetFlag();
    void printHexQba(QByteArray& byteArray);

    QVector<short> m_ecgData;
    QSerialPort* m_serialPort;
    
    QString m_portName;
    bool m_saveStatus;
    QThread* m_thread;

    int             m_level;
    int             m_ampParam;
    int             m_timerInterval;
    int m_currentWorkMode;
    bool m_requestECGDataReplied;
    bool m_verifyECGDataReplied;
    bool m_setECGParamReplied;
};

