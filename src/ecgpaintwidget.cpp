#include <QDebug>
#include <QFileDialog>
#include <QPainter>
#include <QDesktopWidget>
#include <QApplication>
#include "ecgpaintwidget.h"
#include "paramwidget.h"

EcgPaintWidget::EcgPaintWidget(QWidget* parent)
    : QWidget(parent), m_currentPaintIndex(0), m_lastDrawnX(0), m_lastDrawnY(0), m_drawnNumber(0)
{
    setAcceptDrops(true);
    m_heartRate = 0;
    m_ecgPointIndex = m_lastEcgPointIndex = 0;
    m_localEcgFileCount = 0;
    m_isStartSegment = false;
    m_localFileDriver = NULL;
    m_segmentFile.setFileName("");
    m_paintFont = font();
    m_paintFont.setPointSize(10);
    m_paintFont.setWeight(QFont::Bold);
    m_isPauseDrawn = false;
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_flowSpeedValue = ecgParam.ecg_flow_speed;
    m_voltageRangeValue = ecgParam.voltage_range;
    m_intervalTimeMs = m_sampleRateValue = ecgParam.sample_rate;
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid / (0.2f * m_voltageRangeValue);
    m_minVoltage = ecgParam.ecg_min_voltage;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;
    m_ecgAmp = ecgParam.ecg_amp_param;
    setFixedWidth(QApplication::desktop()->screenGeometry().width() * WINDOW_SCALE_TO_SCREEN);
}

EcgPaintWidget::~EcgPaintWidget()
{
    if (m_localFileDriver)
    {
        disconnect(m_localFileDriver, &LocalFileDriver::reload, this, &EcgPaintWidget::onResetPaint);
        disconnect(m_localFileDriver, &LocalFileDriver::haveEcgDataToRead, this, &EcgPaintWidget::onProcessEcgData);

        m_localFileDriver->destroyInstance();
        m_localFileDriver = NULL;
        m_localEcgFileCount = 0;
    }
}

void EcgPaintWidget::onSetViewSpan(int value)
{
    repaint();
}

void EcgPaintWidget::onVoltageRangeChanged(int value)
{
    m_voltageRangeValue = value;
    m_voltageMvPerGridY = ParamWidget::getEcgParam().ecg_voltage_per_grid / (0.2f * m_voltageRangeValue);
    updateGrid();
}

void EcgPaintWidget::onFlowSpeedChanged(int value)
{
    m_flowSpeedValue = value;
    updateGrid();
}

void EcgPaintWidget::onSampleRateChanged(int value)
{
    m_sampleRateValue = value;
    m_intervalTimeMs = m_sampleRateValue;
    updateGrid();
}

void EcgPaintWidget::onResetPaint()
{
    m_lastDrawnX = m_lastDrawnY = 0;
    m_ecgPointIndex = 0;
    m_drawnNumber = 0;
    m_currentPaintIndex = 0;
    m_isPauseDrawn = false;
    m_ecgData.clear();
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

void EcgPaintWidget::onProcessEcgData(const QVector<short>& data)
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
        if ((fileNameWithoutPath.startsWith("ecg_data") && fileNameWithoutPath.endsWith(".txt")) || fileNameWithoutPath.endsWith(".ecg"))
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
    updateGrid();

    onResetPaint();
    m_localEcgFileCount++;
    m_localFileDriver = LocalFileDriver::getInstance(fileName);

    if (1 == m_localEcgFileCount)
    {
        connect(m_localFileDriver, &LocalFileDriver::reload, this, &EcgPaintWidget::onResetPaint);
        connect(m_localFileDriver, &LocalFileDriver::haveEcgDataToRead, this, &EcgPaintWidget::onProcessEcgData);
    }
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
    m_voltageMvPerGridY = value.toDouble() / (0.2f * m_voltageRangeValue);
    updateGrid();
}

void EcgPaintWidget::onSetTimeMsPerGridX(const QString& value)
{
    m_timeMsPerGridX = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetMinVoltage(const QString& value)
{
    m_minVoltage = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetMaxVoltage(const QString& value)
{
    m_maxVoltage = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onUpdateDrawnBytes(int num)
{
    m_drawnNumber += num;
}

void EcgPaintWidget::onSetEcgAmpParam(int mixEcgData)
{
    m_ecgAmp = (mixEcgData >> 16) & 0xffff;
    m_ecgLevel = mixEcgData & 0xffff;
    updateGrid();
    emit ecgLevelChanged(m_ecgLevel);
}

void EcgPaintWidget::onStartSegment(const QString& startTimeString)
{
    m_isStartSegment = true;
    m_startSegmentTime = startTimeString;
}

void EcgPaintWidget::onStopSegment(const QString& stopTimeString)
{
    m_isStartSegment = false;
    m_stopSegmentTime = stopTimeString;
}

void EcgPaintWidget::updateGrid()
{
    m_gridPixmap = QPixmap(this->size());
    m_gridPixmap.fill(Qt::black);

    QPainter painter(&m_gridPixmap);

    int width = this->width();
    int height = this->height();

    m_scaleFactor = height * 1.0f / (m_maxVoltage - m_minVoltage);

    QPen gridPen(QColor(128, 128, 128), 0.5);
    QPen timeTickPen(QColor(255, 255, 0), 2);

    int timeGridSpacing = m_timeMsPerGridX;
    int x;
    for (x = timeGridSpacing; x < width; x += timeGridSpacing)
    {
        painter.setPen(gridPen);
        painter.drawLine(x, 0, x, height);
        if (!(x % m_timeMsPerGridX))
        {
            painter.setPen(timeTickPen);
            painter.drawLine(x, height, x, height - 4);
            painter.drawText(x + 4, height - 4, QString::number(x * m_intervalTimeMs));
        }
    }

    if (QString::number((x - timeGridSpacing) * m_intervalTimeMs) != \
        QString::number(width * m_intervalTimeMs))
    {
        painter.setPen(gridPen);
        painter.drawLine(width - 1, 0, width - 1, height);
        painter.setPen(timeTickPen);
        painter.drawLine(width - 1, height, width - 1, height - 4);
        painter.drawText(width - 26, height - 4, QString::number(width * m_intervalTimeMs));
    }

    painter.setPen(gridPen);
    painter.drawLine(width, 0, width, height);

    double voltageGridSpacing = m_voltageMvPerGridY * m_scaleFactor;
    painter.setPen(gridPen);
    for (double y = height; y > 0; y -= voltageGridSpacing)
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));
    }

    QPen voltagePen(QColor(0, 255, 0), 1);
    painter.setPen(voltagePen);

    int tickLength = 6;
    double y, voltage;
    for (y = height-1, voltage = m_minVoltage; y > 0; y -= voltageGridSpacing, voltage += m_voltageMvPerGridY)
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(2, static_cast<int>(y - 2), QString::number(voltage, 'f', 2));
    }

    painter.drawLine(0, 1, tickLength, 1);
    painter.drawText(2, 10, QString::number(height / (voltageGridSpacing / m_voltageMvPerGridY) + m_minVoltage, 'f', 2));

    /**************************绘制下标签****************************/
    painter.setFont(m_paintFont);

    int baseX = width * 0.8;
    int bottomBaseY = 14;

    QColor bottomLabelColor(255, 255, 255);
    QColor bottomValueColor(0, 255, 0);
    QPen bottomLabelTextPen(bottomLabelColor);
    QPen bottomValueTextPen(bottomValueColor);

    int bottomLabelOffsetX[] = { m_bottomLabelOffsetX + 3 * m_labelIntervalPixel + 10,  m_bottomLabelOffsetX + 6 * m_labelIntervalPixel - 10,  m_bottomLabelOffsetX + 9 * m_labelIntervalPixel - 6 };
    int bottomValueOffsetX[] = { m_bottomLabelOffsetX + 4 * m_labelIntervalPixel + 20,  m_bottomLabelOffsetX + 7 * m_labelIntervalPixel - 6,  m_bottomLabelOffsetX + 10 * m_labelIntervalPixel + 10 };
    int bottomUnitOffsetX[] = { m_bottomLabelOffsetX + 5 * m_labelIntervalPixel,   m_bottomLabelOffsetX + 8 * m_labelIntervalPixel - 16,  m_bottomLabelOffsetX + 11 * m_labelIntervalPixel + 6 };

    painter.fillRect(baseX + bottomLabelOffsetX[0], bottomBaseY - 15, 55, 20, Qt::black);
    painter.fillRect(baseX + bottomLabelOffsetX[1], bottomBaseY - 15, 80, 20, Qt::black);
    painter.fillRect(baseX + bottomLabelOffsetX[2], bottomBaseY - 15, 90, 20, Qt::black);
    // 绘制标签文本
    painter.setPen(bottomLabelTextPen);
    painter.drawText(baseX + bottomLabelOffsetX[0], bottomBaseY, "增益:");
    painter.drawText(baseX + bottomLabelOffsetX[1], bottomBaseY, "电压:");
    painter.drawText(baseX + bottomLabelOffsetX[2], bottomBaseY, "时间:");

    // 绘制数值文本
    painter.setPen(bottomValueTextPen);
    painter.drawText(baseX + bottomValueOffsetX[0], bottomBaseY, QString::number(m_ecgAmp));
    painter.drawText(baseX + bottomValueOffsetX[1], bottomBaseY, QString::number(m_voltageMvPerGridY, 'f', 1));
    painter.drawText(baseX + bottomValueOffsetX[2], bottomBaseY, QString::number(m_timeMsPerGridX * m_intervalTimeMs));

    // 绘制单位文本
    painter.setPen(bottomLabelTextPen);
    painter.drawText(baseX + bottomUnitOffsetX[0], bottomBaseY, "");
    painter.drawText(baseX + bottomUnitOffsetX[1], bottomBaseY, " mV");
    painter.drawText(baseX + bottomUnitOffsetX[2], bottomBaseY, " ms");
    /**************************绘制下标签****************************/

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

    int x1 = m_lastDrawnX;
    int x2 = (m_lastDrawnX + 1) % width;

    for (int i = m_currentPaintIndex; i < m_ecgData.size(); i += m_sampleRateValue)
    {
        if (m_isPauseDrawn)
        {
            return;
        }
        m_ecgPointIndex += m_sampleRateValue;
        short ecgData = m_ecgData[i];
        unsigned short unsignedEcgData = static_cast<unsigned short>(ecgData);
        char max2Bit = (unsignedEcgData >> 14) & 0x3;

        if (1 == max2Bit)
        {
            ecgData <<= 2;
            ecgData >>= 2;
        }
        else if (2 == max2Bit)
        {
            ecgData ^= (1 << 14);
        }
        else
        {
            for (int j = i + 1; j < i + m_sampleRateValue && j < m_ecgData.size(); j++)
            {
                if (1 == m_ecgData[j] >> 14 || 2 == m_ecgData[j] >> 14)
                {
                    max2Bit = 1;
                    break;
                }
            }
        }

        if (m_isStartSegment)
        {
            if (m_segmentFile.fileName().isEmpty())
            {
                QString filePath = QString(RESOURCE_DATA_DIR) + "segment_" + m_startSegmentTime + ".ecg";
                m_segmentFile.setFileName(filePath);
                if (!m_segmentFile.open(QIODevice::Append | QIODevice::WriteOnly))
                {
                    return;
                }
                m_out.setDevice(&m_segmentFile);
            }

            m_out << ecgData << "\n";
        }
        else
        {
            if (!m_segmentFile.fileName().isEmpty())
            {
                m_out.flush();
                m_segmentFile.close();
                m_segmentFile.setFileName("");
            }
        }

        double voltage = ecgData / 1000.0f;
        int y1 = m_lastDrawnY;
        int y2 = static_cast<int>(height - ((voltage - m_minVoltage) * m_voltageRangeValue * 0.2) * m_scaleFactor);

        waveformPainter.setCompositionMode(QPainter::CompositionMode_Source);
        waveformPainter.fillRect(x2, 0, 40, height, Qt::transparent); // 清除当前位置
        waveformPainter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        waveformPainter.setPen(wavePen);
        waveformPainter.drawPoint(x2, y2);

        if (abs(x1 - x2) == 1 && x1 * x2)
        {
            waveformPainter.setPen(wavePen);
            waveformPainter.drawLine(x1, y1, x2, y2);
        }

        if (1 == max2Bit || 2 == max2Bit)
        {
            waveformPainter.setPen(peakPen);
            waveformPainter.drawPoint(x2, y2 + 1);
            m_heartRate = 60000 / (m_ecgPointIndex - m_lastEcgPointIndex);
            m_lastEcgPointIndex = m_ecgPointIndex;
        }

        m_lastDrawnX = x2;
        m_lastDrawnY = y2;
        x1 = x2;
        x2 = (x2 + 1) % width;
    }

    m_currentPaintIndex = m_ecgData.size();


    painter.drawPixmap(0, 0, m_waveformBuffer);

    /**************************绘制上标签****************************/
    painter.setFont(m_paintFont);
    int baseX = width * 0.8;
    int bottomBaseY = 14;

    QColor hrLabelColor(255, 255, 255);
    QColor hrValueColor(0, 255, 0);
    QPen hrLabelTextPen(hrLabelColor);
    QPen hrValueTextPen(hrValueColor);

    painter.fillRect(baseX + m_bottomLabelOffsetX + m_labelIntervalPixel - 4, bottomBaseY - 15, 55, 20, Qt::black);
    // 绘制标签文本
    painter.setPen(hrLabelTextPen);
    painter.drawText(baseX + m_bottomLabelOffsetX + m_labelIntervalPixel, bottomBaseY, "心率:");

    // 绘制数值文本
    painter.setPen(hrValueTextPen);
    painter.drawText(baseX + m_bottomLabelOffsetX + m_labelIntervalPixel + m_labelIntervalPixel + 10, bottomBaseY, QString::number(m_heartRate));
    /**************************绘制上标签****************************/
}