#pragma once

#include <QtWidgets/QWidget>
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
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QSlider>
#include "devicedriver.h"


#define DEFAULT_GRID_NUMBER (16.0f)
#define WINDOW_HEIGHT_SCALE (0.9f)
#define ECG_MV_MAP_TO_PIXEL (100.0f)
#define PEAK_THRESHOLD (500)
#define MIN_PEAK_DISTANCE (100)
#define ECG_UPDATE_NUMBER (10)
#define RISING_WAVE_CHECK_THRESHOLD (700)

class MainWidget : public QWidget
{
    Q_OBJECT

public:
    MainWidget(QWidget *parent = nullptr);
    ~MainWidget();
    const QVector<short> getEcgData() 
    {
        return m_ecgData;
    }

signals:
    void sendEcgData(QVector<short>);

protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void onProcessEcgData(const QVector<short> data);
    void onStopReceiveEcg();
    void drawNextPoint();
    void onSetFlowSpeed(int);
    void onSetViewSpan(int value);
    //void loadData();
    //void nextData();
    void onSetPortName();

private:
    void onLoadEcgData(QString& fileName);

    DeviceDriver* m_ecgModule;
    QThread* m_ecgThread;

    QFile file;
    QTextStream in;
    QVector<short> m_ecgData;
    int maxValue = 0;
    bool isSerialOpen;
    QPushButton* m_startReceive;
    QPushButton* connectButton;
    QPushButton* disconnectButton;
    QComboBox* comBox;
    QTimer* m_drawTimer;
    int m_drawIndex = 0; // 当前绘制的索引
    QSlider* m_ecgFlowSpeed;
    QSlider* m_voltageRange;
    QSlider* m_saveSwitch;
    QLabel* m_countLabel;

    QVector<short> passEcgData;

    QSlider* m_viewSpanEdit;
    int m_scaleValue = 5;
};
