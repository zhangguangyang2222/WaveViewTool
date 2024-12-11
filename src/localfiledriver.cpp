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

unsigned int m_ecgIndex;

// 静态成员初始化
LocalFileDriver* LocalFileDriver::m_instance = nullptr;

LocalFileDriver::LocalFileDriver(const QString& filePath) : m_filePath(filePath) 
{
    m_lastCaptureTimestamp = 0;
    m_max_voltage = 0;
    m_min_voltage = 0;
    m_shreshold_percent = 1.0f * ParamWidget::getEcgParam().ecg_sample_level / ECG_SAMPLE_TOTAL_LEVEL;
    m_ecgIndex = 0;
    ParamWidget::deleteFile(ECG_LOG_FILE);
    m_thread = new QThread();
    this->moveToThread(m_thread);
    QTimer::singleShot(500, this, &LocalFileDriver::sendEcgDataSegment);
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);
    connect(m_thread, &QThread::finished, this, &QObject::deleteLater);

    m_thread->start();
}

LocalFileDriver* LocalFileDriver::getInstance(const QString& filePath)
{
    static QMutex mutex;
    QMutexLocker locker(&mutex);

    if (m_instance == nullptr) 
    {
        m_instance = new LocalFileDriver(filePath);
    }
    return m_instance;
}

LocalFileDriver::~LocalFileDriver()
{
    if (m_thread && m_thread->isRunning()) 
    {
        m_thread->quit();
        m_thread->wait();
    }
}

void LocalFileDriver::sendEcgDataSegment()
{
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
    m_tmpMoreSmoothedBuffer.clear();
    QVector<short> ecgDataSegment;
    for (int i = 0; i < m_ecgData.size(); i++)
    {
#ifdef REMOVE_RED_POINT
        if (1 == (m_ecgData[i] >> 14))
        {
            m_ecgData[i] &= ~(1<<14);
        }

#else
/********************************************************************/
        m_realtimeVerifyRefBuffer.append(m_ecgData[i]);
        if (i < m_realtimeVerifyRefBufferLenth)
        {
            calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
            m_r_wave_voltage_threshold = m_min_voltage + (m_max_voltage - m_min_voltage) * m_shreshold_percent;
        }
#endif
/********************************************************************/

        ecgDataSegment.append(m_ecgData[i]);
        m_ecgIndex++;
        if (!(i % 16))
        {
            QVector<short> smoothedEcgData;
            DeviceDriver::SmoothECGSignal(ecgDataSegment, smoothedEcgData, ecgDataSegment.size());
            int rTrueIndex = DeviceDriver::checkRwaveFromBuffer(smoothedEcgData, m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_r_wave_voltage_threshold);
            if (0 <= rTrueIndex && rTrueIndex < ecgDataSegment.size())
            {
                //有R波
                ecgDataSegment[rTrueIndex] |= (1 << 14); //第15位bit置1以标识R波
            }

            emit haveDataToRead(ecgDataSegment);
            emit updateBytes(ecgDataSegment.size());
            QThread::msleep(10);
            ecgDataSegment.clear();
        }
    }

    emit updateBytes(ecgDataSegment.size());
    emit haveDataToRead(ecgDataSegment);

    m_thread->quit();
}

void LocalFileDriver::calMaxAndMinVoltageFromEcgData(const QVector<short>& ecgData, short& maxVoltage, short& minVoltage)
{
    // 从ecgData中从后往前取width个数据
    if (ecgData.size() < m_realtimeVerifyRefBufferLenth)
    {
        for (int i = 0; i < ecgData.size(); i++)
        {
            maxVoltage = ecgData[i] > maxVoltage ? ecgData[i] : maxVoltage;
        }
        return;
    }

    maxVoltage = ecgData[0];
    minVoltage = ecgData[0]; // 初始化为第一个元素
    
    for (int i = 0; i < ecgData.size(); i++)
    {
        if (ecgData[i] > maxVoltage)
        {
            maxVoltage = ecgData[i];  // 更新最大值
        }
        if (ecgData[i] < minVoltage)
        {
            minVoltage = ecgData[i];  // 更新最小值
        }
    }
}
