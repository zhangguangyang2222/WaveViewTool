#pragma once

#include <QtWidgets/QWidget>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMutexLocker>
#include <QFile>
#include <QTextStream>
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
    void onProcessEcgData(const QVector<short>& data);
    void onResetPaint();
    void onVoltageRangeChanged(int);
    void onFlowSpeedChanged(int);
    void onSampleRateChanged(int);
    void onSetVoltageMvPerGridY(const QString&);
    void onSetMinVoltage(const QString&);
    void onSetMaxVoltage(const QString&);
    void onSetTimeMsPerGridX(const QString&);
    void onPauseDrawn();
    void onStartDrawn();
    void onUpdateDrawnBytes(int);
    void onSetEcgAmpParam(int);
    void onStartSegment(const QString&);
    void onStopSegment(const QString&);

signals:
    void updateBytes(int);
    void ecgLevelChanged(ushort);

protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onSetViewSpan(int value);

private:
    void updateGrid();

    QVector<short> m_ecgData;
    int m_currentPaintIndex = 0;
    int m_lastDrawnX;
    int m_lastDrawnY;

    int m_voltageRangeValue;
    int m_flowSpeedValue;
    int m_sampleRateValue;

    double m_voltageMvPerGridY;
    double m_minVoltage;
    double m_maxVoltage;
    int m_timeMsPerGridX;
    int m_intervalTimeMs = 1;
    int m_lastVoltage;
    ushort m_ecgAmp;
    ushort m_ecgLevel;

    QPixmap m_gridPixmap;
    QPixmap m_waveformBuffer;
    QPixmap m_cachedPixmap;
    QPixmap m_baselineBuffer;

    bool m_isPauseDrawn;

    QFont m_paintFont;
    double m_scaleFactor;
    QMutex m_dataMutex;
    LocalFileDriver* m_localFileDriver;
    int m_drawnNumber;
    int m_heartRate;
    int m_ecgPointIndex;
    int m_lastEcgPointIndex;
    int m_bottomLabelOffsetX = 0;
    int m_labelIntervalPixel = 30;
    int m_localEcgFileCount;
    bool m_isStartSegment;
    QString m_startSegmentTime;
    QString m_stopSegmentTime;
    QFile m_segmentFile;
    QTextStream m_out;
};

