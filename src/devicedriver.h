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

signals:
    void haveEcgDataInSerialPort(const QVector<short> data);
    void ecgStopGenerate();

private slots:
    //void connectCom();
    void readData();

private:
    void writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData);

    QFile file;
    QTextStream in;
    QVector<short> m_ecgData;
    int maxValue = 0;
    QSerialPort* m_serialPort;
    bool isSerialOpen = false;
    QPushButton* connectButton;
    QPushButton* disconnectButton;
    QComboBox* comBox;
    
    bool m_headerChecked =false;
    QString m_portName;
    bool m_saveStatus = false;
    QThread* m_thread;

};

