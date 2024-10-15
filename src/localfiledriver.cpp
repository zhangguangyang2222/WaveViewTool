#include <QTextStream>
#include <QTimer>
#include <QFile>
#include "localfiledriver.h"
#include "windows.h"
#include "paramwidget.h"

LocalFileDriver::LocalFileDriver(QString filePath)
{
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
        ecgDataSegment.append(m_ecgData[i]);
        if (!(i % 16))
        {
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
