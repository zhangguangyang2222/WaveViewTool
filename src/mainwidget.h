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
#include "ecgpaintwidget.h"
#include "paramwidget.h"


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

signals:
    void sendEcgData(QVector<short>);

private slots:
    void onSetPortName();
    void onOpenParamWidget();
     
private:

    DeviceDriver* m_ecgDriver;
    QThread* m_ecgThread;

    QFile file;
    QTextStream in;
    int maxValue = 0;
    bool isSerialOpen;
    QPushButton* m_startReceive;
    QPushButton* connectButton;
    QPushButton* disconnectButton;
    QPushButton* configParamButton;
    QComboBox* comBox;
    int m_drawIndex = 0; // 当前绘制的索引

    QVector<short> passEcgData;
    int m_scaleValue = 5;


    int m_currentPaintIndex;                // 当前绘制的索引（蛇头的位置）
    QPixmap m_passBuffer;                  // 缓存波形的绘制结果
    int m_bufferOffset;                // 用于保存蛇头在缓冲区中的位置
    int m_lastDrawnX;                  // 记录上次蛇头绘制的X坐标
    QTimer* timer;                   // 定时器用于触发绘图更新

    EcgPaintWidget* m_ecgPaintWidget;
    ParamWidget* m_paramWidget;
};
