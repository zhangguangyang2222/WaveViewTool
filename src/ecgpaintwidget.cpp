#include <QDebug>
#include <QFileDialog>
#include <QPainter>
#include "ecgpaintwidget.h"
#include "paramwidget.h"

EcgPaintWidget::EcgPaintWidget(QWidget* parent)
    : QWidget(parent), m_currentPaintIndex(0), m_bufferOffset(0), m_lastDrawnX(0), m_lastDrawnY(0), m_drawnNumber(0)
{
    setAcceptDrops(true);
    m_localFileDriver = NULL;
    m_paintFont = font();
    m_paintFont.setPointSize(10);
    m_paintFont.setWeight(QFont::Bold);
    m_isPauseDrawn = false;
    m_baseLinePosition = ECG_PAINT_RECT_HEIGHT / 2;
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_flowSpeedValue = ecgParam.ecg_flow_speed;
    m_voltageRangeValue = ecgParam.voltage_range;
    m_viewSpanNumberValue = ecgParam.view_span_number;
    m_sampleRateValue = ecgParam.sample_rate;
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;
    setFixedWidth(m_viewSpanNumberValue);
}

EcgPaintWidget::~EcgPaintWidget()
{
}

void EcgPaintWidget::onSetViewSpan(int value)
{
    m_drawIndex = 0;
    repaint();
}

void EcgPaintWidget::onVoltageRangeChanged(int value)
{
    m_voltageRangeValue = value;
}

void EcgPaintWidget::onViewSpanNumberChanged(int value)
{
    m_viewSpanNumberValue = value;
}

void EcgPaintWidget::onFlowSpeedChanged(int value)
{
    m_flowSpeedValue = value;
}

void EcgPaintWidget::onSampleRateChanged(int value)
{
    m_sampleRateValue = value;
}

void EcgPaintWidget::onResetPaint()
{
    m_drawnNumber = 0;
    m_drawIndex = 0;
    m_currentPaintIndex = 0;
    m_isPauseDrawn = false;
    m_ecgData.clear();
    m_passBuffer = QPixmap(this->size());
    m_passBuffer.fill(QColor(0, 0, 0));
    updateGrid();
    repaint();
}

void EcgPaintWidget::onPauseDrawn()
{
    m_isPauseDrawn = true;
    m_cachedPixmap = grab();
}

void EcgPaintWidget::onStartDrawn()
{
    m_isPauseDrawn = false;
}

void EcgPaintWidget::onProcessEcgData(const QVector<short> data)
{
    if (data.size() > 0)
    {
        QMutexLocker locker(&m_dataMutex);
        m_ecgData.append(data);

        if (!m_isPauseDrawn)
        {
            update();
        }
    }
}

void EcgPaintWidget::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls())
    {
        QList<QUrl> urlList = event->mimeData()->urls();
        QString fileName = urlList.at(0).toLocalFile();
        QString fileNameWithoutPath = QFileInfo(fileName).fileName();
        if (fileNameWithoutPath.startsWith("ecg_data") && fileNameWithoutPath.endsWith(".txt"))
        {
            event->acceptProposedAction();
        }
    }
}

void EcgPaintWidget::dropEvent(QDropEvent* event)
{
    QList<QUrl> urlList = event->mimeData()->urls();
    QString fileName = urlList.at(0).toLocalFile();
    qInfo() << "加载文件：" << fileName;

    m_ecgData.clear();
    QVector<short> m_ecgData;
    updateGrid();
    m_passBuffer = QPixmap(this->size());
    m_passBuffer.fill(QColor(0, 0, 0));

    file.close();
    onResetPaint();
    m_localFileDriver = new LocalFileDriver(fileName);
    connect(m_localFileDriver, &LocalFileDriver::haveEcgDataInSerialPort, this, &EcgPaintWidget::onProcessEcgData);
    connect(m_localFileDriver, &LocalFileDriver::updateBytes, this, &EcgPaintWidget::onUpdateDrawnBytes);
}

void EcgPaintWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        onStartDrawn();
    }
    else if (event->button() == Qt::RightButton)
    {
        onPauseDrawn();
    }
}

void EcgPaintWidget::onSetVoltageMvPerGridY(const QString& value)
{
    m_voltageMvPerGridY = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetTimeMsPerGridX(const QString& value)
{
    m_timeMsPerGridX = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetMaxVoltage(const QString& value)
{
    m_maxVoltage = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetBaseLine(int value)
{
    m_baseLinePosition = ECG_PAINT_RECT_HEIGHT - value;
    updateGrid();
}

void EcgPaintWidget::onUpdateDrawnBytes(int num)
{
    m_drawnNumber += num;
}

void EcgPaintWidget::updateGrid()
{
    m_gridPixmap = QPixmap(this->size());
    m_gridPixmap.fill(Qt::black);

    QPainter painter(&m_gridPixmap);

    int width = this->width();
    int height = this->height();

    m_scaleFactor = height * 0.5f / m_maxVoltage;
    double centerY = m_baseLinePosition;

    QPen gridPen(QColor(180, 180, 180), 1, Qt::DashLine);
    QPen baselinePen(QColor(255, 255, 0), 2);

    int timeGridSpacing = static_cast<int>(m_timeMsPerGridX / (m_intervalTimeMs * m_sampleRateValue) * (width * 1.0 / m_viewSpanNumberValue));
    int xTime = 0;
    for (int x = 0; x < width; x += timeGridSpacing) 
    {
        painter.setPen(gridPen);
        painter.drawLine(x, 0, x, height);
        painter.setPen(baselinePen);
        painter.drawText(x + 2, centerY + 12, QString::number(xTime));
        xTime += m_timeMsPerGridX;
    }

    double voltageGridSpacing = m_voltageMvPerGridY * m_scaleFactor;
    painter.setPen(gridPen);
    for (double y = centerY; y > 0; y -= voltageGridSpacing)
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));
    }
    for (double y = centerY; y < height; y += voltageGridSpacing)
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));
    }

    painter.setPen(baselinePen);
    painter.drawLine(0, static_cast<int>(centerY), width, static_cast<int>(centerY));

    QPen arrowPen(QColor(255, 255, 0), 2);
    painter.setPen(arrowPen);
    painter.drawLine(0, static_cast<int>(centerY), 13, static_cast<int>(centerY));
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) - 5);
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) + 5);
    painter.drawLine(2, static_cast<int>(centerY) - 5, 2, static_cast<int>(centerY) + 5);

    QPen voltagePen(QColor(0, 255, 0), 1);
    painter.setPen(voltagePen);

    int tickLength = 10;
    for (double y = centerY - voltageGridSpacing, voltage = m_voltageMvPerGridY; y > 0; y -= voltageGridSpacing, voltage += m_voltageMvPerGridY)
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), "+" + QString::number(voltage, 'f', 2));
    }

    painter.drawLine(0, static_cast<int>(centerY), tickLength, static_cast<int>(centerY));
    painter.drawText(tickLength + 5, static_cast<int>(centerY - 2), QString::number(0));

    for (double y = centerY + voltageGridSpacing, voltage = -m_voltageMvPerGridY; y < height; y += voltageGridSpacing, voltage -= m_voltageMvPerGridY)
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), QString::number(voltage, 'f', 2));
    }

    m_waveformBuffer = QPixmap(this->size());
    m_waveformBuffer.fill(Qt::transparent);
}

void EcgPaintWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    if (m_isPauseDrawn)
    {
        QPainter painter(this);
        painter.drawPixmap(0, 0, m_cachedPixmap);
        
        return;
    }
    QMutexLocker locker(&m_dataMutex);

    if (m_ecgData.empty())
    {
        return;
    }

    QPainter painter(this);
    painter.drawPixmap(0, 0, m_gridPixmap);

    QPainter waveformPainter(&m_waveformBuffer);
    QPen wavePen(QColor(2, 225, 215), 1.5);
    QPen peakPen(QColor(255, 0, 0), 4);

    int width = this->width();
    int height = this->height();

    double centerY = m_baseLinePosition;

    int x1 = m_lastDrawnX;
    int x2 = (m_lastDrawnX + 1) % width;

    for (int i = m_currentPaintIndex; i < m_ecgData.size(); i+=m_sampleRateValue)
    {
        if (m_isPauseDrawn)
        {
            return;
        }
        short ecgData = m_ecgData[i];
        //R波的最高两位是01，普通负值ecg最高两位是11
        char max2Bit = ecgData >> 14;

        if (1 == max2Bit)
        {
            ecgData <<= 2;
            ecgData >>= 2;
        }

        double voltage = ecgData / 1000.0f;
        int y1 = m_lastDrawnY;
        int y2 = static_cast<int>(centerY - (voltage * m_voltageRangeValue * 0.2) * m_scaleFactor);

        if (abs(x1 - x2) == 1)
        {
            waveformPainter.setPen(wavePen);
            waveformPainter.drawLine(x1, y1, x2, y2);
        }
        if (1 == max2Bit)
        {
            waveformPainter.setPen(peakPen);
            waveformPainter.drawPoint(x2, y2+1);
        }

        if (x1 * x2 == 0)
        {
            m_waveformBuffer.fill(Qt::transparent);
        }

        x1 = x2;
        m_lastDrawnY = y2;
        m_lastDrawnX = x2;
        x2 = (x2 + 1) % width;
    }

    m_currentPaintIndex = m_ecgData.size();
    painter.drawPixmap(0, 0, m_waveformBuffer);
    painter.setFont(m_paintFont);

    QPen currentTextPen(QColor(243, 197, 12));
    painter.setPen(currentTextPen);

    painter.fillRect(width * 0.8 + 200, 0, 180, 20, Qt::black);
    painter.drawText(width * 0.8 + 200, 15, "当前值: " + QString::number(m_ecgData.last()/1000.0f, 'f', 2) + " mV");

    painter.fillRect(width * 0.8 + 100, 0, 100, 20, Qt::black);
    painter.drawText(width * 0.8 + 100, 15, "数量: " + QString::number(m_drawnNumber));

    QPen ytextPen(QColor(2, 225, 215));
    painter.setPen(ytextPen);
    painter.drawText(width * 0.8 + 100, height - 10, "电压: " + QString::number(m_voltageMvPerGridY) + "mV");

    QPen xtextPen(QColor(255, 255, 255));
    painter.setPen(xtextPen);
    painter.drawText(width * 0.8 + 240, height - 10, "时间: " + QString::number(m_timeMsPerGridX) + "ms");
}