#include <QDebug>
#include <QFileDialog>
#include <QTime>
#include <QDateTime>
#include "devicedriver.h"
#include "windows.h"
#include "paramwidget.h"

const unsigned char requestECGDataCmd[7] = { 0x0A, 0x08, 0x02, 0x00, 0x01, 0x15, 0x0F };
const unsigned char stopECGDataCmd[7] = { 0x0A, 0x08, 0x02, 0x00, 0xFF, 0x13, 0x0F };
unsigned char setLevelCmd[8] = { 0x0A, 0x06, 0x03, 0x0a, 0x08, 0x00, 0x22, 0x0F };
unsigned char stopNoticeCmd[7] = { 0x0A, 0x09, 0x02, 0x00, 0xff, 0x14, 0x0F };

const unsigned char verifyECGDataCmd[7] = { 0x0A, 0x07, 0x02, 0x17, 0x70, 0x9A, 0x0F };
const unsigned char verifyECGDataCmdReply[7] = { 0x0A, 0x07, 0x02, 0x17, 0x70, 0x9A, 0x0F };

DeviceDriver::DeviceDriver()
{
    m_serialPort = NULL;
    m_currentWorkMode = NONE_MODE;
    m_requestECGDataReplied = false;
    m_verifyECGDataReplied = false;
    m_setECGParamReplied = false;
    m_saveStatus = false;
    m_max_voltage = m_min_voltage = 0;
    
    m_ecgIndex = m_lastCaptureIndex = 0;
    m_preLevel = ParamWidget::getEcgParam().ecg_sample_level;
    m_shreshold_percent = 1.0f * m_preLevel / ECG_SAMPLE_TOTAL_LEVEL;

    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_saveStatus = ecgParam.save_switch;
    m_ecgAmp = ecgParam.ecg_amp_param;

    m_serialPort = new QSerialPort();
    connect(m_serialPort, &QSerialPort::readyRead, this, &DeviceDriver::readData);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &DeviceDriver::handleSerialError);

    m_thread = new QThread();
    this->moveToThread(m_thread);
    m_serialPort->moveToThread(m_thread);
    m_thread->start();
}

DeviceDriver::~DeviceDriver()
{
    if (NULL != m_thread)
    {
        if (m_thread->isRunning())
        {
            m_thread->quit();
            m_thread->wait();
        }

        delete m_thread;
        m_thread = NULL;
    }

    if (NULL != m_serialPort)
    {
        if (m_serialPort->isOpen())
        {
            m_serialPort->close();
        }
        delete m_serialPort;
        m_serialPort = NULL;
    }
}

void DeviceDriver::resetFlag()
{
    m_currentWorkMode = NONE_MODE;
    m_requestECGDataReplied = false;
    m_verifyECGDataReplied = false;
    m_setECGParamReplied = false;
    m_serialPort->clear();
}

void DeviceDriver::onOpenSerialPort(const QString& newPortName)
{
    if (m_serialPort->isOpen()) 
    {
        return;
    }

    m_serialPort->setPortName(newPortName);
    m_serialPort->setBaudRate(QSerialPort::Baud115200, QSerialPort::AllDirections);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);
    m_serialPort->setParity(QSerialPort::NoParity);
    m_serialPort->setStopBits(QSerialPort::OneStop);

    if (!m_serialPort->open(QIODevice::ReadWrite))
    {
        return;
    }

    m_portName = newPortName;
    ParamWidget::getEcgParam().ecg_device_port_name = newPortName;
    ParamWidget::saveConfig("EcgParam/ecg_device_port_name", newPortName);
    resetFlag();
    qInfo("success to open serial port");
}

void DeviceDriver::onStartReceive()
{
    m_startTimeString = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
    m_ecgIndex = m_lastCaptureIndex = 0;
    m_ecgData.clear();
    m_realtimeVerifyRefBuffer.clear();
    m_tmpMoreSmoothedBuffer.clear();
    if (m_serialPort->isOpen())
    {
        resetFlag();

        QByteArray qbaStart(reinterpret_cast<const char*>(requestECGDataCmd), sizeof(requestECGDataCmd));
        int writeBytesCount = m_serialPort->write(qbaStart);
        if (0 > writeBytesCount)
        {
            qCritical("serial port send start cmd fail");
        }
        else
        {
            m_currentWorkMode = REQUEST_ECG_DATA_MODE;
            m_requestECGDataReplied = false;
        }

    }
    else
    {
        qCritical("serial port is not open!!");
    }
}

void DeviceDriver::onStopReceive()
{
    m_ecgData.clear();
    if (m_serialPort->isOpen())
    {
        QByteArray qbaStop(reinterpret_cast<const char*>(stopECGDataCmd), sizeof(stopECGDataCmd));
        int writeBytesCount = m_serialPort->write(qbaStop);
        if (0 > writeBytesCount)
        {
            qCritical("serial port send stop cmd fail");
        }
        else
        {
            //解析回复包也要走REQUEST_ECG_DATA_MODE模式
            m_currentWorkMode = REQUEST_ECG_DATA_MODE;
            m_requestECGDataReplied = false;
        }
    }
    else
    {
        qCritical("serial port is not open!!");
    }
}

void DeviceDriver::onVerifyEcg()
{
    m_ecgData.clear();
    if (m_serialPort->isOpen())
    {
        resetFlag();

        QByteArray qba(reinterpret_cast<const char*>(verifyECGDataCmd), sizeof(verifyECGDataCmd));
        int writeBytesCount = m_serialPort->write(qba);
        if (0 > writeBytesCount)
        {
            qCritical("serial port write fail");
        }
        else
        {
            m_currentWorkMode = VERIFY_ECG_DATA_MODE;
            m_verifyECGDataReplied = false;
        }
    }
    else
    {
        qCritical("serial port is not open!!");
    }
}

void DeviceDriver::onSetEcgParam(int mixEcgData)
{
    m_ecgAmp = (mixEcgData >> 16) & 0xffff;
    m_preLevel = mixEcgData & 0xffff;
    qInfo("startEcg enter, m_ecgAmp:%d m_preLevel:%d\n", m_ecgAmp, m_preLevel);
    onOpenSerialPort(m_portName);
    sendEcgLevel();
}

void DeviceDriver::sendEcgLevel()
{
    qInfo("onSetEcgLevel enter, value: %d", m_preLevel);

    int writeBytesCount = 0;

    setLevelCmd[4] = m_preLevel;
    setLevelCmd[5] = m_ecgAmp;
    setLevelCmd[6] = setLevelCmd[0] + setLevelCmd[1] + setLevelCmd[2] + setLevelCmd[3] + setLevelCmd[4] + setLevelCmd[5];

    QByteArray qba(reinterpret_cast<const char*>(setLevelCmd), sizeof(setLevelCmd));
    if (m_serialPort && m_serialPort->isOpen())
    {
        writeBytesCount = m_serialPort->write(qba);
        if (0 > writeBytesCount)
        {
            qCritical("serial port write fail");
        }
        else
        {
            m_currentWorkMode = SET_ECG_PARAM_MODE;
            m_setECGParamReplied = false;
        }
    }
}

void DeviceDriver::onCloseSerialPort()
{
    if (NULL == m_serialPort)
    {
        qCritical("serial port pointer is NULL");
        return;
    }

    if (m_serialPort->isOpen())
    {
        QByteArray qba(reinterpret_cast<const char*>(stopECGDataCmd), sizeof(stopECGDataCmd));
        m_serialPort->write(qba);

        QByteArray qba2(reinterpret_cast<const char*>(stopNoticeCmd), sizeof(stopNoticeCmd));
        m_serialPort->write(qba2);

        QThread::msleep(100);
        m_serialPort->close();
        qInfo("serial port is closed");
    }
}

void DeviceDriver::printHexQba(const QByteArray& byteArray)
{
    QString result;
    for (int i = 0; i < byteArray.size(); ++i)
    {
        result += QString("%1 ").arg(static_cast<unsigned char>(byteArray[i]), 2, 16, QChar('0')).toUpper();
    }

    qInfo() << result.trimmed();
}


void DeviceDriver::readData()
{
    if (NONE_MODE == m_currentWorkMode)
    {
        m_serialPort->readAll();
        return;
    }
    QByteArray rcvdata;

    while (m_serialPort->bytesAvailable())
    {
        rcvdata.append(m_serialPort->readAll());

        switch (m_currentWorkMode)
        {
        case VERIFY_ECG_DATA_MODE:
            //该模式是先收ECG DATA，几秒钟以后再收到回复,与下面两种模式有区别
            if (CHECK_ECG_DATA(rcvdata))
            {
                //printHexQba(rcvdata);

                if (rcvdata.size() > 15 && rcvdata.size() % 2 == 0)
                {
                    QByteArray ecgdata = rcvdata.mid(4, 12);
                    for (int i = 0; i < ecgdata.size() - 1; i += 2)
                    {
                        unsigned char high = (unsigned char)ecgdata.at(i);
                        unsigned char low = (unsigned char)ecgdata.at(i + 1);
                        short value = (high << 8) | low;

                        value = ECG_SCALE(value);
                        m_ecgData.append(value);

                        m_realtimeVerifyRefBuffer.append(value);
                    }

                    emit haveEcgDataToRead(m_ecgData);
                    emit updateBytes(m_ecgData.size());
                    m_ecgData.clear();
                }
                else
                {
                    qWarning() << "Error data size!";
                    return;
                }
            }
            else if (CHECK_VERIFY_ECG_DATA_REPLY(rcvdata))
            {
                qInfo() << "VERIFY_ECG_DATA_MODE|CHECK_VERIFY_ECG_DATA_REPLY| success";
                m_verifyECGDataReplied = true;
                if (1 == rcvdata.at(3))
                {
                    qDebug() << "VERIFY_ECG_DATA_MODE|CHECK_VERIFY_ECG_DATA_REPLY| success";
                    m_verifyECGDataReplied = true;
                    if (1 == rcvdata.at(3))
                    {
                        calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
                        m_r_wave_voltage_threshold = m_min_voltage + (m_max_voltage - m_min_voltage) * m_shreshold_percent;

                        emit verifyEcgStatus(true);
                    }
                    else
                    {
                        qCritical() << "verify max/min voltage failed!";
                        emit verifyEcgStatus(false);
                    }
                }
                else
                {
                    qCritical() << "VERIFY_ECG_DATA_MODE|CHECK_VERIFY_ECG_DATA_REPLY| failed!" << rcvdata.toHex();
                    emit verifyEcgStatus(false);
                }

                break;

        case REQUEST_ECG_DATA_MODE:
            // 读取ECG data模式
            if (!m_requestECGDataReplied)
            {
                if (CHECK_REQUEST_ECG_DATA_REPLY(rcvdata))
                {
                    qInfo() << "REQUEST_ECG_DATA_MODE|CHECK_REQUEST_ECG_DATA_REPLY| success";
                    m_requestECGDataReplied = true;
                    continue;
                }
                else
                {
                    qCritical() << "REQUEST_ECG_DATA_MODE|CHECK_REQUEST_ECG_DATA_REPLY| failed!" << rcvdata.toHex();
                    continue;
                }
            }
            else
            {
                if (CHECK_ECG_DATA(rcvdata))
                {
                    if (rcvdata.size() > 15 && rcvdata.size() % 2 == 0)
                    {
                        QByteArray ecgdata = rcvdata.mid(4, 12);
                        for (int i = 0; i < ecgdata.size() - 1; i += 2)
                        {
                            unsigned char high = (unsigned char)ecgdata.at(i);
                            unsigned char low = (unsigned char)ecgdata.at(i + 1);
                            short value = (high << 8) | low;

                            value = ECG_SCALE(value);
                            m_ecgData.append(value);
                        }

                        //m_currentIndex += m_ecgData.size();

                        QVector<short> smoothedEcgData;
                        SmoothECGSignal(m_ecgData, smoothedEcgData, m_ecgData.size());
                        int rTrueIndex = checkRwaveFromBuffer(smoothedEcgData, m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_r_wave_voltage_threshold);
                        if (0 <= rTrueIndex && rTrueIndex < m_ecgData.size())
                        {
                            //有R波
                            m_ecgData[rTrueIndex] ^= (1 << 14);
                        }

                        emit haveEcgDataToRead(m_ecgData);
                        emit updateBytes(m_ecgData.size());

                        if (m_saveStatus)
                        {
                            QString filePath = QString(RESOURCE_DATA_DIR) + "all_" + m_startTimeString + ".ecg";
                            ParamWidget::writeECGDataToFile(filePath, m_ecgData);
                        }
                        m_ecgData.clear();
                    }
                    else
                    {
                        qWarning() << "Error data size!";
                        return;
                    }
                }
                else
                {
                    qCritical() << "VERIFY_ECG_DATA_MODE|CHECK_VERIFY_ECG_DATA_REPLY| failed!" << rcvdata.toHex();
                }
            }

            break;

        case SET_ECG_PARAM_MODE:
            // 读取设置档位后的回复
            if (CHECK_SET_ECG_LEVEL_REPLY(rcvdata, setLevelCmd, m_preLevel))
            {
                qInfo() << "SET_ECG_PARAM_MODE|CHECK_SET_ECG_LEVEL_REPLY| success";
                m_setECGParamReplied = true;
                //设置参数成功后帮单道仪打印出来相关信息,Byte[3:9]
                unsigned char first_high = (unsigned char)rcvdata.at(5);
                unsigned char first_low = (unsigned char)rcvdata.at(6);
                short first_voltage = (first_high << 8) | first_low;

                unsigned char second_high = (unsigned char)rcvdata.at(7);
                unsigned char second_low = (unsigned char)rcvdata.at(8);
                short second_voltage = (second_high << 8) | second_low;
            }
            else
            {
                qCritical() << "SET_ECG_PARAM_MODE|CHECK_SET_ECG_LEVEL_REPLY| failed!" << rcvdata.toHex();
            }

            break;

        default:
            break;
            }
        }
    }
}

void DeviceDriver::onSetSaveStatus(int value)
{
    m_saveStatus = value;
}

void DeviceDriver::handleSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError) 
    {
        qInfo() << "Serial port disconnected or error occurred:" << m_serialPort->errorString();
        m_serialPort->close();
        emit serialPortChanged();
    }
}

void DeviceDriver::calMaxAndMinVoltageFromEcgData(const QVector<short>& ecgData, short& maxVoltage, short& minVoltage)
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


/*********************************/
short DeviceDriver::summary(QVector<short>& data, int startIndex, int endIndex)
{
    short sum = 0;
    if (data.size() - 1 < endIndex || startIndex > endIndex)
    {
        return 0xFFFF;
    }
    for (int i = startIndex; i < endIndex + 1; i++)
    {
        sum += data[i];
    }

    return sum;
}

void DeviceDriver::SmoothECGSignal(QVector<short>& input_ecg, QVector<short>& output_ecg, int window_size)
{
    // 如果数据长度小于窗口大小，则调整窗口大小
    if (input_ecg.size() < window_size)
    {
        window_size = input_ecg.size();
        if (window_size == 0)
        {
            return;
        }
    }
    // 确保 output_ecg 的大小与 input_ecg 相同
    output_ecg.resize(input_ecg.size());

    QVector<double> temp(input_ecg.size(), 0.0);  // 使用临时 double 数组来计算


    int count = 0;
    double sum = 0;
    


    for (int i = 0; i < window_size / 2 && i < input_ecg.size(); i++)
    {
        sum += input_ecg[i];
        count++;
    }

    // 计算平滑值
    for (int i = 0; i < input_ecg.size(); i++)
    {
        // 添加窗口右侧新元素（如果存在）
        if (i + window_size / 2 < input_ecg.size())
        {
            sum += input_ecg[i + window_size / 2];
            count++;
        }

        // 计算平均并存储结果
        temp[i] = sum / count;

        // 移除窗口左侧旧元素（如果存在）
        if (i - window_size / 2 >= 0)
        {
            sum -= input_ecg[i - window_size / 2];
            count--;
        }
    }

    // 将平滑结果存入 output_ecg 中
    for (int i = 0; i < input_ecg.size(); i++)
    {
        output_ecg[i] = static_cast<short>(temp[i]);
    }
}

int DeviceDriver::checkIndexForRwave(QVector<short>& input_ecg, int front_ref_len, int voltage_threshold)
{
    short prev_avg = 0;

    for (int i = front_ref_len; i < input_ecg.size(); i++)
    {
        prev_avg = 1.0f * summary(input_ecg, i - front_ref_len, i - 1) / front_ref_len;
        if (prev_avg <= voltage_threshold && input_ecg[i] >= voltage_threshold)
        {
            return i;
        }
    }

    return -1;
}

int DeviceDriver::checkRwaveFromBuffer(const QVector<short>& ecg_data, QVector<short>& tmp_more_smoothed_buffer, int front_ref_buf_len, int threshold_voltage)
{
    tmp_more_smoothed_buffer.append(ecg_data);

    int truncateBeginIndex = tmp_more_smoothed_buffer.size() - ecg_data.size() - front_ref_buf_len;
    int truncateLength = front_ref_buf_len + ecg_data.size();
    if (truncateBeginIndex < 0 || (truncateBeginIndex + truncateLength) > tmp_more_smoothed_buffer.size())
    {
        return -1;
    }

    tmp_more_smoothed_buffer = tmp_more_smoothed_buffer.mid(truncateBeginIndex, truncateLength);

    int rIndex = checkIndexForRwave(tmp_more_smoothed_buffer, front_ref_buf_len, threshold_voltage);

    if (rIndex >= front_ref_buf_len && \
        rIndex - front_ref_buf_len < ecg_data.size())
    {
        return rIndex - front_ref_buf_len;
    }

    return -1;
}