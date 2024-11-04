#include <QTextStream>
#include <QTimer>
#include <QFile>
#include "localfiledriver.h"
#include <QDateTime>
#include "windows.h"
#include "paramwidget.h"
#include "smoothline.h"
#include <QDebug>
#include <QMutexLocker>

unsigned int m_ecgIndex;

// 静态成员初始化
LocalFileDriver* LocalFileDriver::m_instance = nullptr;

LocalFileDriver::LocalFileDriver(const QString& filePath) : m_filePath(filePath) 
{
    m_lastCaptureTimestamp = 0;
    m_max_voltage = 700;
    m_min_voltage = 0;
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
        if (m_realtimeVerifyRefBuffer.size() > m_realtimeVerifyRefBufferLenth)
        {
            m_realtimeVerifyRefBuffer = m_realtimeVerifyRefBuffer.mid(m_realtimeVerifyRefBuffer.size() - m_realtimeVerifyRefBufferLenth, m_realtimeVerifyRefBufferLenth);
        }
#endif
/********************************************************************/

        ecgDataSegment.append(m_ecgData[i]);
        m_ecgIndex++;
        if (!(i % 16))
        {
#ifndef REMOVE_RED_POINT
            /********************************************************************/
            calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
            QVector<short> smoothedEcgData;
            ac::SmoothECGSignal(ecgDataSegment, smoothedEcgData, ecgDataSegment.size());
            m_tmpMoreSmoothedBuffer.append(smoothedEcgData);

            int truncateBeginIndex = m_tmpMoreSmoothedBuffer.size() - ecgDataSegment.size() - m_frontRefBufLen;
            int truncateLength = m_frontRefBufLen + ecgDataSegment.size();
            
            if (truncateBeginIndex < 0 || (truncateBeginIndex + truncateLength) > m_tmpMoreSmoothedBuffer.size())
            {
                continue;
            } 
            m_tmpMoreSmoothedBuffer = m_tmpMoreSmoothedBuffer.mid(truncateBeginIndex, truncateLength);

            int rIndex = ac::checkIndexForRwave(m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_max_voltage * 1.0f * m_level);
            if (rIndex >= m_frontRefBufLen && rIndex - m_frontRefBufLen < ecgDataSegment.size() && ecgDataSegment[rIndex - m_frontRefBufLen] > 0)
            {
                int diff = m_ecgIndex - m_lastCaptureTimestamp;
                if (diff < m_realtimeVerifyRefBufferLenth / 3)
                {
                    continue;
                }

                m_lastCaptureTimestamp = m_ecgIndex;
                ecgDataSegment[rIndex - m_frontRefBufLen] |= (1 << 14); //第15位bit置1以标识R波
            }

            /********************************************************************/
#else
            ParamWidget::writeECGDataToFile("./ecg_data_bak.txt", ecgDataSegment);
#endif
            emit haveEcgDataInSerialPort(ecgDataSegment);
            emit updateBytes(ecgDataSegment.size());
            QThread::msleep(10);
            ecgDataSegment.clear();
        }
    }

    emit updateBytes(ecgDataSegment.size());
    emit haveEcgDataInSerialPort(ecgDataSegment);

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
