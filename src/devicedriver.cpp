#include <QDebug>
#include <QFileDialog>
#include <QTime>
#include <QDateTime>
#include "devicedriver.h"
#include "windows.h"
#include "paramwidget.h"
#include "smoothline.h"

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
    m_lastCaptureTimestamp = 0;
    m_max_voltage = m_min_voltage = 0;
    m_preLevel = 8;
    m_totalLevel = 10;
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_saveStatus = ecgParam.save_switch;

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

void DeviceDriver::setPortName(QString portName)
{
    m_portName = portName;
}

void DeviceDriver::resetFlag()
{
    m_currentWorkMode = NONE_MODE;
    m_requestECGDataReplied = false;
    m_verifyECGDataReplied = false;
    m_setECGParamReplied = false;
    m_serialPort->clear();
}

void DeviceDriver::openSerialPort()
{
    if (m_serialPort->isOpen()) 
    {
        return;
    }

    m_serialPort->setPortName(m_portName);
    m_serialPort->setBaudRate(QSerialPort::Baud115200, QSerialPort::AllDirections);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);
    m_serialPort->setParity(QSerialPort::NoParity);
    m_serialPort->setStopBits(QSerialPort::OneStop);

    if (!m_serialPort->open(QIODevice::ReadWrite))
    {
        return;
    }

    resetFlag();
    qDebug("success to open serial port");
}

void DeviceDriver::onStartReceive()
{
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
    byte ampParam = (mixEcgData >> 16) & 0xff;
    byte level = (mixEcgData >> 8) & 0xff;
    byte timerInterval = mixEcgData & 0xff;

    m_ampParam = ampParam;
    m_preLevel = level;
    m_timerInterval = timerInterval;
    qInfo("startEcg enter, m_ampParam:%d m_preLevel:%d m_timerInterval:%d\n", m_ampParam, m_preLevel, m_timerInterval);
    openSerialPort();
    sendEcgLevel();
}

void DeviceDriver::sendEcgLevel()
{
    qInfo("onSetEcgLevel enter, value: %d", m_preLevel);

    int writeBytesCount = 0;

    setLevelCmd[3] = m_timerInterval;
    setLevelCmd[4] = m_preLevel;
    setLevelCmd[5] = m_ampParam;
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

void DeviceDriver::closeSerialPort()
{
    if (NULL == m_serialPort)
    {
        qDebug("serial port pointer is NULL");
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
        qDebug("serial port is closed");
    }
}

void DeviceDriver::printHexQba(QByteArray& byteArray)
{
    QString result;
    for (int i = 0; i < byteArray.size(); ++i)
    {
        result += QString("%1 ").arg(static_cast<unsigned char>(byteArray[i]), 2, 16, QChar('0')).toUpper();
    }

    qDebug() << result.trimmed();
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
                    }
#ifdef SMOOTH_ALG
                    //ac::SmoothECGSignal(m_ecgData, m_ecgData.size(), VOLTAGE_THRESHOLD);
#endif
                    emit haveEcgDataInSerialPort(m_ecgData);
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
                qDebug() << "VERIFY_ECG_DATA_MODE|CHECK_VERIFY_ECG_DATA_REPLY| success";
                m_verifyECGDataReplied = true;
                if (1 == rcvdata.at(3))
                {
                    //校准成功帮单道仪打印出来最大最小值,Byte[4:7]
                    unsigned char max_high = (unsigned char)rcvdata.at(4);
                    unsigned char max_low = (unsigned char)rcvdata.at(5);
                    m_max_voltage = (max_high << 8) | max_low;

                    unsigned char min_high = (unsigned char)rcvdata.at(6);
                    unsigned char min_low = (unsigned char)rcvdata.at(7);
                    m_min_voltage = (min_high << 8) | min_low;
                    qInfo() << "-----------------------------------------------\n";
                    qInfo() << "max voltage:" << m_max_voltage << "   [hex:" << " 0x" + QString::number(m_max_voltage, 16).toUpper() << "]";
                    qInfo() << "min voltage:" << m_min_voltage << "   [hex:" << " 0x" + QString::number(m_min_voltage, 16).toUpper() << "]";
                    qInfo() << "amplify channel:" << static_cast<int>(rcvdata.at(8));
                    qInfo() << "-----------------------------------------------\n";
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
                    qDebug() << "REQUEST_ECG_DATA_MODE|CHECK_REQUEST_ECG_DATA_REPLY| success";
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
                    //qDebug() << "REQUEST_ECG_DATA_MODE|CHECK_ECG_DATA|type:" << static_cast<int>(rcvdata.at(3));
                    if (1 == rcvdata.at(3))
                    {
                        //qInfo() << "Notice Thread To Capture Image ............ \
                        //             timestamp:" << QDateTime::currentMSecsSinceEpoch() \
                        //                << "diff(ms):" << QDateTime::currentMSecsSinceEpoch() - m_lastCaptureTimestamp;
                        //m_lastCaptureTimestamp = QDateTime::currentMSecsSinceEpoch();
                    }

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
                            if (m_realtimeVerifyRefBuffer.size() > m_realtimeVerifyRefBufferLenth)
                            {
                                m_realtimeVerifyRefBuffer = m_realtimeVerifyRefBuffer.mid(m_realtimeVerifyRefBuffer.size() - m_realtimeVerifyRefBufferLenth, m_realtimeVerifyRefBufferLenth);
                            }
                        }
                        
                        calMaxAndMinVoltageFromEcgData(m_realtimeVerifyRefBuffer, m_max_voltage, m_min_voltage);
#ifdef SMOOTH_ALG
                        QVector<short> smoothedEcgData;
                        ac::SmoothECGSignal(m_ecgData, smoothedEcgData, m_ecgData.size());
                        m_tmpMoreSmoothedBuffer.append(smoothedEcgData);

                        int truncateBeginIndex = m_tmpMoreSmoothedBuffer.size() - m_ecgData.size() - m_frontRefBufLen;
                        int truncateLength = m_frontRefBufLen + m_ecgData.size();
                        if (truncateBeginIndex < 0 || (truncateBeginIndex + truncateLength) > m_tmpMoreSmoothedBuffer.size())
                        {
                            break;
                        }
                        m_tmpMoreSmoothedBuffer = m_tmpMoreSmoothedBuffer.mid(truncateBeginIndex, truncateLength);

                        int rIndex = ac::checkIndexForRwave(m_tmpMoreSmoothedBuffer, m_frontRefBufLen, m_max_voltage * 1.0f * m_preLevel / m_totalLevel);

                        if (rIndex >= m_frontRefBufLen && rIndex - m_frontRefBufLen < m_ecgData.size() && m_ecgData[rIndex - m_frontRefBufLen] > 0)
                        {
                            qDebug() << "R-->diff:" << QDateTime::currentMSecsSinceEpoch() - m_lastCaptureTimestamp;
                            if (m_realtimeVerifyRefBuffer.size() > 2000 && QDateTime::currentMSecsSinceEpoch() - m_lastCaptureTimestamp > 1000)
                            {
                                Sleep(1000000);
                            }
                            m_lastCaptureTimestamp = QDateTime::currentMSecsSinceEpoch();
                            //有R波
                            m_ecgData[rIndex - m_frontRefBufLen] |= (1 << 14); //第15位bit置1以标识R波
                        }
#endif
                        emit haveEcgDataInSerialPort(m_ecgData); 
                        emit updateBytes(m_ecgData.size());

                        if (m_saveStatus)
                        {
                            writeECGDataToFile("./ecg_data.txt", m_ecgData);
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
                qDebug() << "SET_ECG_PARAM_MODE|CHECK_SET_ECG_LEVEL_REPLY| success";
                m_setECGParamReplied = true;
                //设置参数成功后帮单道仪打印出来相关信息,Byte[3:9]
                unsigned char first_high = (unsigned char)rcvdata.at(5);
                unsigned char first_low = (unsigned char)rcvdata.at(6);
                short first_voltage = (first_high << 8) | first_low;

                unsigned char second_high = (unsigned char)rcvdata.at(7);
                unsigned char second_low = (unsigned char)rcvdata.at(8);
                short second_voltage = (second_high << 8) | second_low;

                m_totalLevel = rcvdata.at(3);
                m_preLevel = rcvdata.at(4);
                qInfo() << "-----------------------------------------------\n";
                qInfo() << "total level:" << m_totalLevel;
                qInfo() << "preselection level:" << m_preLevel;
                qInfo() << "first voltage:" << first_voltage << "   [hex:" << " 0x" + QString::number(first_voltage, 16).toUpper() << "]";
                qInfo() << "second voltage:" << second_voltage << "   [hex:" << " 0x" + QString::number(second_voltage, 16).toUpper() << "]";
                qInfo() << "amplify channel:" << static_cast<int>(rcvdata.at(9));
                qInfo() << "-----------------------------------------------\n";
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

void DeviceDriver::writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData)
{
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) {
        qWarning() << "Could not open file" << fileName << "for writing";
        return;
    }

    QTextStream out(&file);

    for (short value : ecgData) {
        out << value << "\n";
    }

    file.close();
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

void DeviceDriver::calMaxAndMinVoltageFromEcgData(QVector<short> ecgData, short& maxVoltage, short& minVoltage)
{
    // 从ecgData中从后往前取width个数据
    if (ecgData.isEmpty())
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


