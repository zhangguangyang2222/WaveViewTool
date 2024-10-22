#pragma once
#include <QObject>
#include <QApplication>
#include <QThread>

//#define REMOVE_RED_POINT

class LocalFileDriver : public QObject
{
    Q_OBJECT

public:
    LocalFileDriver(QString filePath);
    ~LocalFileDriver();

public slots:
    void sendEcgDataSegment();

signals:
    void haveEcgDataInSerialPort(const QVector<short> data);
    void updateBytes(int);
private:
    void writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData);
    void calMaxAndMinVoltageFromEcgData(QVector<short> ecgData, short& maxVoltage, short& minVoltage);

    QString m_filePath;
    QThread* m_thread;
    QVector<short> m_ecgData;


    short m_max_voltage;
    short m_min_voltage;
    const int m_realtimeVerifyRefBufferLenth = 2048;
    QVector<short> m_realtimeVerifyRefBuffer;
    QVector<short> m_tmpMoreSmoothedBuffer;
    const int m_frontRefBufLen = 3;
    qint64 m_lastCaptureTimestamp;
};

