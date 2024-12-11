#ifndef LOCAL_LOAD_H
#define LOCAL_LOAD_H

#include <QObject>
#include <QApplication>
#include <QThread>

//#define REMOVE_RED_POINT

class LocalFileDriver : public QObject
{
    Q_OBJECT

public:
    static LocalFileDriver* getInstance(const QString& filePath);
    ~LocalFileDriver();
    
public slots:
    void sendEcgDataSegment();

signals:
    void haveDataToRead(const QVector<short> data);
    void updateBytes(int);

private:
    explicit LocalFileDriver(const QString& filePath);
    void calMaxAndMinVoltageFromEcgData(const QVector<short>& ecgData, short& maxVoltage, short& minVoltage);
    LocalFileDriver(const LocalFileDriver&) = delete;
    LocalFileDriver& operator=(const LocalFileDriver&) = delete;

    QString m_filePath;
    QThread* m_thread;
    QVector<short> m_ecgData;
    short m_max_voltage;
    short m_min_voltage;
    const int m_realtimeVerifyRefBufferLenth = 2048;
    QVector<short> m_realtimeVerifyRefBuffer;
    QVector<short> m_tmpMoreSmoothedBuffer;
    const int m_frontRefBufLen = 1;
    qint64 m_lastCaptureTimestamp;
    static LocalFileDriver* m_instance;
    float m_shreshold_percent;
    short m_r_wave_voltage_threshold;
};

#endif