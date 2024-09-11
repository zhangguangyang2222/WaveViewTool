#include "devicedriver.h"
#include <QDebug>
#include <QFileDialog>
#include "windows.h"
#include "paramwidget.h"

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
        m_serialPort->clear();
        // 发送开始采集指令
        byte buf1[7] = { 0 };
        int i = 0;
        buf1[i++] = 0x0A;
        buf1[i++] = 0x08;
        buf1[i++] = 0x02;
        buf1[i++] = 0x00;
        buf1[i++] = 0x01;
        buf1[i++] = 0x15;
        buf1[i++] = 0x0f;

        QByteArray qba1((char*)buf1, i);
        int writeBytesCount = m_serialPort->write(qba1);
        if (0 > writeBytesCount)
        {
            qCritical("sendToMotorCenterZero serial port write fail");
        }
        //qDebug() << "writeBytesCount: " << writeBytesCount;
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
    if (isSerialOpen)
    {
        if (!m_headerChecked)
        {
            // 读取前6个字节
            QByteArray header = m_serialPort->read(6);
            // 检查是否匹配预期的头部
            if (header.size() == 6 &&
                header.at(0) == 0x0a &&
                header.at(1) == 0x08 &&
                header.at(2) == 0x01 &&
                header.at(3) == 0x01 &&
                header.at(4) == 0x14 &&
                header.at(5) == 0x0f)
            {
                // 头部匹配，可以开始接收心电数据
                m_headerChecked = true;
            }
            else
            {
                // 头部不匹配，可能需要处理错误情况
                return;
            }
        }

        // 已经确认了头部，可以开始处理心电数据
        //QByteArray rcvdata = m_serialPort->readAll();
        QByteArray rcvdata;
        if (m_serialPort->waitForReadyRead(1000)) // 1秒超时
        {
            if (m_serialPort->bytesAvailable() > 0)
            {
                rcvdata = m_serialPort->readAll();
                // 处理接收到的数据
            }
            else
            {
                qDebug() << "read no data!";
                return;
            }
        }
        else
        {
            // 等待超时
            qDebug() << "read timeout!";
            emit ecgStopGenerate();
        }

        //qDebug() << "rcvdata size: " << rcvdata.size();
        // 按照每两个字节为一组，组成十六进制数
        for (int i = 0; i < rcvdata.size() - 1; i += 2)
        {
            unsigned char high = (unsigned char)rcvdata.at(i);
            unsigned char low = (unsigned char)rcvdata.at(i+1);
            short value = (high << 8) | low;
            //qDebug() << "value:" << value;

            m_ecgData.append(value);

            //if (m_ecgData.size() % 2 == 0)
            {
                // 刷新绘图
                //repaint();

            }
        }

        emit haveEcgDataInSerialPort(m_ecgData);
        if(m_saveStatus)
        writeECGDataToFile("./ecg_data.txt", m_ecgData);
        //Sleep(100);
        m_ecgData.clear();

        // 刷新绘图或者其他处理
        //for (short value : m_ecgData)
        //{
        //    qDebug() << "Received value:" << value;
        //}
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


