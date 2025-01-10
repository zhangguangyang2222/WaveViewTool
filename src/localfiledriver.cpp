#include <QTextStream>
#include <QTimer>
#include <QFile>
#include "localfiledriver.h"
#include <QDateTime>
#include "windows.h"
#include "paramwidget.h"
#include <QDebug>
#include <QMutexLocker>
#include "devicedriver.h"

// 静态成员初始化
LocalFileDriver* LocalFileDriver::m_instance = nullptr;
QMutex LocalFileDriver::m_mutex;

LocalFileDriver::LocalFileDriver(const QString& filePath) : m_filePath(filePath)
{
    m_max_voltage = 0;
    m_min_voltage = 0;
    m_readIndex = 0;
    m_thread = new QThread();
    this->moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, [this]() {
            m_timer = new QTimer();
            m_timer->setInterval(10);
            connect(m_timer, &QTimer::timeout, this, &LocalFileDriver::onTimeout);
            connect(this, &LocalFileDriver::stopTimer, [this]() {m_timer->stop(); });
        });

    m_thread->start();
    QTimer::singleShot(100, this, &LocalFileDriver::onLoadEcgFile);
}

LocalFileDriver* LocalFileDriver::getInstance(const QString& filePath)
{
    QMutexLocker locker(&m_mutex);
    if (m_instance == nullptr)
    {
        m_instance = new LocalFileDriver(filePath);
    }
    else
    {
        m_instance->reloadFile(filePath);
    }
    return m_instance;
}

LocalFileDriver::~LocalFileDriver()
{
    QThread::msleep(100);
    if (m_thread)
    {
        if (m_thread->isRunning())
        {
            m_thread->quit();
            m_thread->wait();
        }

        delete m_thread;
        m_thread = nullptr;
    }

    if (m_timer)
    {
        m_timer->stop();
        delete m_timer;
        m_timer = nullptr;
    }
}

void LocalFileDriver::destroyInstance()
{
    QMutexLocker locker(&m_mutex);
    if (m_instance)
    {
        delete m_instance;
        m_instance = nullptr;
    }
}

void LocalFileDriver::reloadFile(const QString& filePath)
{
    emit stopTimer();
    m_filePath = filePath;
    m_realtimeVerifyRefBuffer.clear();
    emit reload();
    QTimer::singleShot(100, this, &LocalFileDriver::onLoadEcgFile);
}

void LocalFileDriver::onTimeout()
{
    QMutexLocker locker(&m_ecgDataMutex);

    m_readIndex += 16;
    QVector<short> ecgDataSegment;

    if (m_readIndex > m_ecgData.size() - 1)
    {
        m_timer->stop();
        ecgDataSegment = ecgDataSegment.mid(m_readIndex - 16, m_ecgData.size() - m_readIndex - 1);
        emit haveEcgDataToRead(ecgDataSegment);
        return;
    }

    for (int i = m_readIndex - 16; i < m_readIndex; i++)
    {
        m_realtimeVerifyRefBuffer.append(m_ecgData[m_readIndex]);
        if (i == m_realtimeVerifyRefBufferLenth)
        {
            calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
        }

        ecgDataSegment.append(m_ecgData[i]);
    }

    QVector<short> smoothedEcgData;
    DeviceDriver::SmoothECGSignal(ecgDataSegment, smoothedEcgData, ecgDataSegment.size());

    float r_wave_voltage_threshold = m_min_voltage + (m_max_voltage - m_min_voltage) * 1.0 * ParamWidget::getEcgParam().ecg_sample_level / ECG_SAMPLE_TOTAL_LEVEL;
    int rTrueIndex = DeviceDriver::checkRwaveFromBuffer(smoothedEcgData, m_tmpMoreSmoothedBuffer, m_frontRefBufLen, r_wave_voltage_threshold);
    if (0 <= rTrueIndex && rTrueIndex < ecgDataSegment.size())
    {
        ecgDataSegment[rTrueIndex] ^= (1 << 14);
    }

    emit haveEcgDataToRead(ecgDataSegment);
}

void LocalFileDriver::onLoadEcgFile()
{
    QMutexLocker locker(&m_ecgDataMutex);
    m_ecgData.clear();
#ifdef QT_DEBUG
    Q_ASSERT(!m_filePath.isEmpty());
    QFile file(m_filePath);
    Q_ASSERT(file.open(QIODevice::ReadOnly | QIODevice::Text));
#else
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return;
    }
#endif
    QTextStream in(&file);
    while (!in.atEnd())
    {
        QString line = in.readLine();
        bool ok;
        short value = line.toShort(&ok);
        if (ok)
        {
            m_ecgData.append(value);
        }
    }

    file.close();

    m_timer->start();
}

void LocalFileDriver::calMaxAndMinVoltageFromEcgData(const QVector<short>& m_ecgData, short& maxVoltage, short& minVoltage)
{
    // 从m_ecgData中从后往前取width个数据
    if (m_ecgData.size() < m_realtimeVerifyRefBufferLenth)
    {
        for (int i = 0; i < m_ecgData.size(); i++)
        {
            maxVoltage = m_ecgData[i] > maxVoltage ? m_ecgData[i] : maxVoltage;
        }
        return;
    }

    maxVoltage = m_ecgData[0];
    minVoltage = m_ecgData[0]; // 初始化为第一个元素
    
    for (int i = 0; i < m_ecgData.size(); i++)
    {
        if (m_ecgData[i] > maxVoltage)
        {
            maxVoltage = m_ecgData[i];  // 更新最大值
        }
        if (m_ecgData[i] < minVoltage)
        {
            minVoltage = m_ecgData[i];  // 更新最小值
        }
    }
}
