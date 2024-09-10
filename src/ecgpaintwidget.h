#pragma once

#include <QtWidgets/QWidget>
#include <QTextStream>
#include <QStringList>
#include <QTime>
#include <QThread>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include "devicedriver.h"


#define DEFAULT_GRID_NUMBER (16.0f)
#define WINDOW_HEIGHT_SCALE (0.9f)
#define ECG_MV_MAP_TO_PIXEL (100.0f)
#define PEAK_THRESHOLD (500)
#define MIN_PEAK_DISTANCE (100)
#define ECG_UPDATE_NUMBER (10)
#define RISING_WAVE_CHECK_THRESHOLD (700)

class EcgPaintWidget : public QWidget
{
    Q_OBJECT

public:
    EcgPaintWidget(QWidget* parent = nullptr);
    ~EcgPaintWidget();
    const QVector<short> getEcgData()
    {
        return m_ecgData;
    }

public slots:
    void onProcessEcgData(const QVector<short> data);
    void onStopReceiveEcg();
    void onResetReceive();
    void onSaveSwitchChanged(int);
    void onVoltageRangeChanged(int);
    void onViewSpanNumberChanged(int);
    void onFlowSpeedChanged(int);

signals:
    void sendEcgData(QVector<short>);

protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void onSetFlowSpeed(int);
    void onSetViewSpan(int value);
    void updateWaveform();         // 更新波形的函数

private:
    void onLoadEcgData(QString& fileName);

    DeviceDriver* m_ecgDriver;
    QThread* m_ecgThread;
    QFile file;
    QTextStream in;
    QVector<short> m_ecgData;
    int maxValue = 0;
    bool isSerialOpen;
    QTimer* m_drawTimer;
    int m_drawIndex = 0;                    // 当前绘制的索引
    int m_scaleValue = 5;
    int m_currentPaintIndex = 0;                // 当前绘制的索引（蛇头的位置）
    QPixmap m_passBuffer;                  // 缓存波形的绘制结果
    int m_bufferOffset;                // 用于保存蛇头在缓冲区中的位置
    int m_lastDrawnX;                  // 记录上次蛇头绘制的X坐标

    int m_saveSwitchValue;
    int m_voltageRangeValue;
    int m_viewSpanNumberValue;
    int m_flowSpeedValue;
};

