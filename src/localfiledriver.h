#pragma once
#include <QObject>
#include <QApplication>
#include <QThread>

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

