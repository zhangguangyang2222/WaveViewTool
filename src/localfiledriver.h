#pragma once

#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTime>
#include <QLabel>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QComboBox>
#include <QThread>
#include <QByteArray>

class LocalFileDriver : public QObject
{
    Q_OBJECT

public:
    LocalFileDriver(QString filePath);
    ~LocalFileDriver();

public slots:
    void sendEcgDataSegment();

signals:
    void haveEcgDataInSerialPort(const QVector<short> data);
    void updateBytes(int);
private:
    QString m_filePath;
    QThread* m_thread;
    QVector<short> m_ecgData;
};

