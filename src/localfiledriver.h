#ifndef LOCAL_LOAD_H
#define LOCAL_LOAD_H

#include <QObject>
#include <QApplication>
#include <QThread>
#include <QMutex>

//#define REMOVE_RED_POINT

class LocalFileDriver : public QObject
{
    Q_OBJECT

public:
    static LocalFileDriver* getInstance(const QString& filePath);
    ~LocalFileDriver();
    void destroyInstance();
    
public slots:
    void sendEcgDataSegment();
    void onSetEcgLevel(ushort level);

signals:
    void haveEcgDataToRead(const QVector<short> data);
    void updateBytes(int);
    void reload();

private:
    explicit LocalFileDriver(const QString& filePath);
    void calMaxAndMinVoltageFromEcgData(const QVector<short>& ecgData, short& maxVoltage, short& minVoltage);
    LocalFileDriver(const LocalFileDriver&) = delete;
    LocalFileDriver& operator=(const LocalFileDriver&) = delete;
    void reloadFile(const QString& filePath);

    QString m_filePath;
    QThread* m_thread;
    QVector<short> m_ecgData;
    short m_max_voltage;
    short m_min_voltage;
    const int m_realtimeVerifyRefBufferLenth = 2048;
    QVector<short> m_realtimeVerifyRefBuffer;
    QVector<short> m_tmpMoreSmoothedBuffer;
    const int m_frontRefBufLen = 1;
    static LocalFileDriver* m_instance;
    float m_shreshold_percent;
    short m_r_wave_voltage_threshold;
    static QMutex m_mutex;
    bool m_isStartSending;
};

#endif