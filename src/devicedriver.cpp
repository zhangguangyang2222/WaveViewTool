#include "devicedriver.h"
#include <QDebug>
#include <QFileDialog>
#include "windows.h"
#include "paramwidget.h"

const unsigned char startCmd[7] = { 0x0A, 0x08, 0x02, 0x00, 0x01, 0x15, 0x0F };
const unsigned char stopCmd[7] = { 0x0A, 0x08, 0x02, 0x00, 0xFF, 0x13, 0x0F };
unsigned char setLevelCmd[8] = { 0x0A, 0x06, 0x03, 0x0a, 0x08, 0x00, 0x22, 0x0F };
unsigned char stopNoticeCmd[7] = { 0x0A, 0x09, 0x02, 0x00, 0xff, 0x14, 0x0F };

DeviceDriver::DeviceDriver()
{
    m_serialPort = NULL;
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_saveStatus = ecgParam.save_switch;

    m_serialPort = new QSerialPort();
    connect(m_serialPort, &QSerialPort::readyRead, this, &DeviceDriver::readData);

    m_thread = new QThread();
    this->moveToThread(m_thread);
    m_serialPort->moveToThread(m_thread);
    m_thread->start();
}

DeviceDriver::~DeviceDriver()
{
    if (NULL != m_serialPort)
    {
        closeSerialPort();
        delete m_serialPort;
        m_serialPort = NULL;
    }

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
}

void DeviceDriver::setPortName(QString portName)
{
    m_portName = portName;
}

void DeviceDriver::openSerialPort()
{
    qDebug("openSerialPort enter, current thread: %p", QThread::currentThread());

    m_serialPort->setPortName(m_portName);
    m_serialPort->setBaudRate(QSerialPort::Baud115200, QSerialPort::AllDirections);//设置波特率和读写方向
    m_serialPort->setDataBits(QSerialPort::Data8);		                          //数据位为8位
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);                     //无流控制
    m_serialPort->setParity(QSerialPort::NoParity);	                              //无校验位
    m_serialPort->setStopBits(QSerialPort::OneStop);                              //一位停止位

    if (!m_serialPort->open(QIODevice::ReadWrite))
    {
        qCritical("open serial port %s fail", comBox->currentText().toLocal8Bit().data());
        return;
    }

    isSerialOpen = true;
    qDebug("success to open serial port");
}

void DeviceDriver::onStartReceive()
{
    m_ecgData.clear();
    m_headerChecked = false; // 用于标记是否已经检查过头部
    
    if (m_serialPort->isOpen())
    {
        m_ecgWork = true;
        m_serialPort->clear();
        QByteArray qba1(reinterpret_cast<const char*>(startCmd), sizeof(startCmd));
        int writeBytesCount = m_serialPort->write(qba1);
        qDebug() << "writeBytesCount: " << writeBytesCount;
    }
    else
    {
        qCritical("serial port is not open!!");
    }
}

void DeviceDriver::closeSerialPort()
{
    qDebug("closeSerialPort enter, current thread: %p", QThread::currentThread());
    if (NULL == m_serialPort)
    {
        qDebug("serial port pointer is NULL");
        return;
    }

    if (m_serialPort->isOpen())
    {
        isSerialOpen = false;
        m_serialPort->close();
        qDebug("serial port is closed");
    }
}

void DeviceDriver::readData()
{
    if (!m_ecgWork)
    {
        m_serialPort->readAll();
        return;
    }
    QByteArray rcvdata;

    while (m_serialPort->bytesAvailable())
    {
        rcvdata.append(m_serialPort->readAll());

        if (m_isSetEcgLevel)
        {
            if (rcvdata.size() == 12 &&
                rcvdata.at(0) == 0x0a &&
                rcvdata.at(1) == 0x06 &&
                rcvdata.at(2) == 0x07 &&
                rcvdata.at(3) == setLevelCmd[3] &&
                rcvdata.at(4) == m_level &&
                static_cast<unsigned char>(rcvdata.at(10)) == (static_cast<unsigned char>(rcvdata.at(0) + \
                    rcvdata.at(1) + \
                    rcvdata.at(2) + \
                    rcvdata.at(3) + \
                    rcvdata.at(4) + \
                    rcvdata.at(5) + \
                    rcvdata.at(6) + \
                    rcvdata.at(7) + \
                    rcvdata.at(8) + \
                    rcvdata.at(9)) & 0xff) &&
                rcvdata.at(11) == 0x0f)
            {
                qDebug() << "Receive Ecg Reply ...";
            }
            else if (rcvdata.size() == 10 &&
                rcvdata.at(0) == 0x0a &&
                rcvdata.at(1) == 0x07 &&
                rcvdata.at(2) == 0x05 &&
                static_cast<unsigned char>(rcvdata.at(8)) == (static_cast<unsigned char>(rcvdata.at(0) + \
                    rcvdata.at(1) + \
                    rcvdata.at(2) + \
                    rcvdata.at(3) + \
                    rcvdata.at(4) + \
                    rcvdata.at(5) + \
                    rcvdata.at(6) + \
                    rcvdata.at(7)) & 0xff) &&
                rcvdata.at(9) == 0x0f)
            {
                qDebug() << "Single Lead Ecg Device Notice To Capture Image";
            }
        }
        else
        {
            if (!m_ecgWork)
            {
                onStartReceive();
            }
            else
            {
                // 接收前面一段参考数据
                if (!m_startHeaderChecked)
                {
                    if (rcvdata.at(0) == 0x0a &&
                        rcvdata.at(1) == 0x08 &&
                        rcvdata.at(2) == 0x01 &&
                        rcvdata.at(3) == 0x01 &&
                        rcvdata.at(4) == 0x14 &&
                        rcvdata.at(5) == 0x0f)
                    {
                        m_startHeaderChecked = true;
                        continue;
                    }
                    else
                    {
                        qCritical() << "Check reply failed!, Restart!" << rcvdata.toHex();
                        continue;
                    }
                }

                for (int i = 0; i < rcvdata.size() - 1; i += 2)
                {
                    unsigned char high = (unsigned char)rcvdata.at(i);
                    unsigned char low = (unsigned char)rcvdata.at(i + 1);
                    short value = (high << 8) | low;
                    m_ecgData.append(value);
                }

                emit haveEcgDataInSerialPort(m_ecgData);
                if (m_saveStatus)
                {
                    writeECGDataToFile("./ecg_data.txt", m_ecgData);
                }
                m_ecgData.clear();

            }
        }
    }
}

void DeviceDriver::writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData)
{
    // 打开文件以追加模式
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) {
        qWarning() << "Could not open file" << fileName << "for writing";
        return;
    }

    // 创建文本流
    QTextStream out(&file);

    // 写入ECG数据
    for (short value : ecgData) {
        out << value << "\n";
    }

    // 关闭文件
    file.close();
}


void DeviceDriver::onSetSaveStatus(int value)
{
    m_saveStatus = value;
}

void DeviceDriver::onSetEcgParam(int mixEcgData)
{
    byte ampParam = (mixEcgData >> 16) & 0xff;
    byte level = (mixEcgData >> 8) & 0xff;
    byte timerInterval = mixEcgData & 0xff;
    
    m_ampParam = ampParam;
    m_level = level;
    m_timerInterval = timerInterval;
    qInfo("startEcg enter, m_ampParam:%d m_level:%d m_timerInterval:%d\n", m_ampParam, m_level, m_timerInterval);
    openSerialPort();
    sendEcgLevel();
}

void DeviceDriver::sendEcgLevel()
{
    qInfo("onSetEcgLevel enter, value: %d", m_level);

    int writeBytesCount = 0;

    setLevelCmd[3] = m_timerInterval;
    setLevelCmd[4] = m_level;
    setLevelCmd[5] = m_ampParam;
    setLevelCmd[6] = setLevelCmd[0] + setLevelCmd[1] + setLevelCmd[2] + setLevelCmd[3] + setLevelCmd[4] + setLevelCmd[5];
    for (int i = 0; i < sizeof(setLevelCmd); i++)
        qDebug() << hex << setLevelCmd[i];
    QByteArray qba1(reinterpret_cast<const char*>(setLevelCmd), sizeof(setLevelCmd));
    if (m_serialPort && m_serialPort->isOpen())
    {
        writeBytesCount = m_serialPort->write(qba1);
        if (0 > writeBytesCount)
        {
            qCritical("serial port write fail");
        }
        else
        {
            m_isSetEcgLevel = true;
            m_ecgWork = true;
        }
    }
}
