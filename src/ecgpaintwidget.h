#pragma once

#include <QtWidgets/QWidget>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMutexLocker>
#include "devicedriver.h"
#include "localfiledriver.h"

#define ECG_PAINT_RECT_HEIGHT 800

class EcgPaintWidget : public QWidget
{
    Q_OBJECT

public:
    EcgPaintWidget(QWidget* parent = nullptr);
    ~EcgPaintWidget();

public slots:
    void onProcessEcgData(const QVector<short> data);
    void onResetPaint();
    void onVoltageRangeChanged(int);
    void onViewSpanNumberChanged(int);
    void onFlowSpeedChanged(int);
    void onSampleRateChanged(int);
    void onSetVoltageMvPerGridY(const QString&);
    void onSetMaxVoltage(const QString&);
    void onSetTimeMsPerGridX(const QString&);
    void onPauseDrawn();
    void onStartDrawn();
    void onSetBaseLine(int);
    void onUpdateDrawnBytes(int);
    void onSetEcgAmpParam(int);

signals:
    void updateBytes(int);

protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onSetViewSpan(int value);

private:
    void updateGrid();

    QFile file;
    QTextStream in;
    QVector<short> m_ecgData;
    int maxValue = 0;
    int m_drawIndex = 0;
    int m_scaleValue = 5;
    int m_currentPaintIndex = 0;
    QPixmap m_passBuffer;
    QPixmap m_gridBuffer;
    int m_bufferOffset;
    int m_lastDrawnX;
    int m_lastDrawnY;

    int m_voltageRangeValue;
    int m_viewSpanNumberValue;
    int m_flowSpeedValue;
    int m_sampleRateValue;

    double m_voltageMvPerGridY;
    double m_maxVoltage;
    int m_timeMsPerGridX;
    int m_intervalTimeMs = 1;
    int m_lastVoltage;
    int m_ampParam;

    QPixmap m_gridPixmap;
    QPixmap m_waveformBuffer;
    QPixmap m_cachedPixmap;
    QPixmap m_baselineBuffer;

    bool m_isPauseDrawn;
    int m_baseLinePosition;

    QFont m_paintFont;
    double m_scaleFactor;
    QMutex m_dataMutex;
    LocalFileDriver* m_localFileDriver;
    int m_drawnNumber;
    int m_heartRate;
    int m_ecgPointIndex;
    int m_lastEcgPointIndex;
};

