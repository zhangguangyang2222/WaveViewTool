#ifndef LOCAL_LOAD_H
#define LOCAL_LOAD_H

#include <QObject>
#include <QApplication>
#include <QThread>
#include <QMutex>
#include <QTimer>

//#define REMOVE_RED_POINT

class LocalFileDriver : public QObject
{
    Q_OBJECT

public:
    static LocalFileDriver* getInstance(const QString& filePath);
    ~LocalFileDriver();
    void destroyInstance();
    
public slots:
    void onLoadEcgFile();

signals:
    void haveEcgDataToRead(const QVector<short>& data);
    void updateBytes(int);
    void reload();
    void stopTimer();

private slots:
    void onTimeout();

private:
    explicit LocalFileDriver(const QString& filePath);
    void calMaxAndMinVoltageFromEcgData(const QVector<short>& ecgData, short& maxVoltage, short& minVoltage);
    LocalFileDriver(const LocalFileDriver&) = delete;
    LocalFileDriver& operator=(const LocalFileDriver&) = delete;
    void reloadFile(const QString& filePath);

    QString m_filePath;
    QThread* m_thread;
    short m_max_voltage;
    short m_min_voltage;
    const int m_realtimeVerifyRefBufferLenth = 2048;
    QVector<short> m_realtimeVerifyRefBuffer;
    QVector<short> m_tmpMoreSmoothedBuffer;
    const int m_frontRefBufLen = 1;
    static LocalFileDriver* m_instance;
    static QMutex m_mutex;
    QTimer* m_timer;
    QVector<short> m_ecgData;
    unsigned int m_readIndex;
    QMutex m_ecgDataMutex;
};

#endif