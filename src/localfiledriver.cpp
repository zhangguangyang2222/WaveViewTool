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
    m_isStartSending = false;
    m_shreshold_percent = 1.0f * ParamWidget::getEcgParam().ecg_sample_level / ECG_SAMPLE_TOTAL_LEVEL;
    m_thread = new QThread();
    this->moveToThread(m_thread);

    m_thread->start();
    QTimer::singleShot(100, this, &LocalFileDriver::sendEcgDataSegment);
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
    m_isStartSending = false;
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
    m_filePath = filePath;
    m_isStartSending = false;
    m_realtimeVerifyRefBuffer.clear();
    emit reload();
    QTimer::singleShot(100, this, &LocalFileDriver::sendEcgDataSegment);
}

void LocalFileDriver::sendEcgDataSegment()
{
    QVector<short> m_ecgData;
    m_isStartSending = true;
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
        if (!m_isStartSending)
        {
            return;
        }
        QString line = in.readLine();
        bool ok;
        short value = line.toShort(&ok);
        if (ok)
        {
            m_ecgData.append(value);
        }
    }

    file.close();
    QVector<short> ecgDataSegment;
    for (int i = 0; i < m_ecgData.size(); i++)
    {
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents | QEventLoop::ExcludeSocketNotifiers);
        if (!m_isStartSending)
        {
            return;
        }
#ifdef REMOVE_RED_POINT
        if (1 == (m_ecgData[i] >> 14))
        {
            m_ecgData[i] &= ~(1 << 14);
        }

#else
        /********************************************************************/
        m_realtimeVerifyRefBuffer.append(m_ecgData[i]);
        if (i == m_realtimeVerifyRefBufferLenth)
        {
            calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
            m_r_wave_voltage_threshold = m_min_voltage + (m_max_voltage - m_min_voltage) * m_shreshold_percent;
        }
#endif
        ecgDataSegment.append(m_ecgData[i]);
        if (!(i % 16))
        {
#ifndef REMOVE_RED_POINT
            QVector<short> smoothedEcgData;
            DeviceDriver::SmoothECGSignal(ecgDataSegment, smoothedEcgData, ecgDataSegment.size());

            int rTrueIndex = DeviceDriver::checkRwaveFromBuffer(smoothedEcgData, m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_r_wave_voltage_threshold);
            if (0 <= rTrueIndex && rTrueIndex < ecgDataSegment.size())
            {
                //有R波
                ecgDataSegment[rTrueIndex] |= (1 << 14); //第15位bit置1以标识R波
            }
#else
            SingleLeadECGDeviceSettingWidget::writeECGDataToFile("./ecg_data_bak.txt", ecgDataSegment);
#endif
            emit haveEcgDataToRead(ecgDataSegment);
            QThread::msleep(10);
            ecgDataSegment.clear();
        }
}

    emit haveEcgDataToRead(ecgDataSegment);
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

void LocalFileDriver::onSetEcgLevel(ushort level)
{
    m_shreshold_percent = 1.0 * level / ECG_SAMPLE_TOTAL_LEVEL;
    m_r_wave_voltage_threshold = m_min_voltage + (m_max_voltage - m_min_voltage) * m_shreshold_percent;
}
