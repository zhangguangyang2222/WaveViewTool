#include <QTextStream>
#include <QTimer>
#include <QFile>
#include "localfiledriver.h"
#include <QDateTime>
#include "windows.h"
#include "paramwidget.h"
#include "smoothline.h"

LocalFileDriver::LocalFileDriver(QString filePath)
{
    m_lastCaptureTimestamp = 0;
    m_max_voltage = m_min_voltage = 0;

    m_thread = new QThread();
    this->moveToThread(m_thread);
    
    QTimer::singleShot(500, this, &LocalFileDriver::sendEcgDataSegment);
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);
    connect(m_thread, &QThread::finished, this, &QObject::deleteLater);

    m_thread->start();
    m_filePath = filePath;
}

LocalFileDriver::~LocalFileDriver()
{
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

            int rIndex = ac::checkIndexForRwave(m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_max_voltage * 1.0f * 0.7);

            if (rIndex >= m_frontRefBufLen && rIndex - m_frontRefBufLen < ecgDataSegment.size() && ecgDataSegment[rIndex - m_frontRefBufLen] > 0)
            {
                m_lastCaptureTimestamp = QDateTime::currentMSecsSinceEpoch();
                //有R波
                ecgDataSegment[rIndex - m_frontRefBufLen] |= (1 << 14); //第15位bit置1以标识R波
            }

            /********************************************************************/
#else
            writeECGDataToFile("./ecg_data_bak.txt", ecgDataSegment);
#endif
            emit haveEcgDataInSerialPort(ecgDataSegment);
            emit updateBytes(ecgDataSegment.size());
            QThread::msleep(10);
            ecgDataSegment.clear();
        }
    }

#ifdef NONE
    int rIndex = ac::SmoothECGSignal(ecgDataSegment, ecgDataSegment.size(), VOLTAGE_THRESHOLD);
    if (rIndex && ecgDataSegment[rIndex] > 0)
    {
        //有R波
        ecgDataSegment[rIndex] |= (1 << 14); //第15位bit置1以标识R波
    }
#endif
    emit updateBytes(ecgDataSegment.size());
    emit haveEcgDataInSerialPort(ecgDataSegment);

    m_thread->quit();
}

void LocalFileDriver::calMaxAndMinVoltageFromEcgData(QVector<short> ecgData, short& maxVoltage, short& minVoltage)
{
    // 从ecgData中从后往前取width个数据
    if (ecgData.size() < 400)
    {
        return;
    }

    maxVoltage = ecgData[0]; // 初始化为第一个元素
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

void LocalFileDriver::writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData)
{
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) 
    {
        return;
    }

    QTextStream out(&file);

    for (short value : ecgData) 
    {
        out << value << "\n";
    }

    file.close();
}
