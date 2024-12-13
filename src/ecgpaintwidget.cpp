#include <QDebug>
#include <QFileDialog>
#include <QPainter>
#include "ecgpaintwidget.h"
#include "paramwidget.h"

EcgPaintWidget::EcgPaintWidget(QWidget* parent)
    : QWidget(parent), m_currentPaintIndex(0), m_lastDrawnX(0), m_lastDrawnY(0), m_drawnNumber(0)
{
    setAcceptDrops(true);
    m_heartRate = 0;
    m_ecgPointIndex = m_lastEcgPointIndex = 0;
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
    m_intervalTimeMs = m_sampleRateValue = ecgParam.sample_rate;
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;
    m_ampParam = ecgParam.ecg_amp_param;
    setFixedWidth(m_viewSpanNumberValue);
}

EcgPaintWidget::~EcgPaintWidget()
{
}

void EcgPaintWidget::onSetViewSpan(int value)
{
    repaint();
}

void EcgPaintWidget::onVoltageRangeChanged(int value)
{
    m_voltageRangeValue = value;
    updateGrid();
}

void EcgPaintWidget::onViewSpanNumberChanged(int value)
{
    m_viewSpanNumberValue = value;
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

    onResetPaint();
    m_localFileDriver = LocalFileDriver::getInstance(fileName);
    // 断开已有的信号连接，避免重复连接
    disconnect(m_localFileDriver, &LocalFileDriver::haveDataToRead, this, &EcgPaintWidget::onProcessEcgData);
    disconnect(m_localFileDriver, &LocalFileDriver::updateBytes, this, &EcgPaintWidget::onUpdateDrawnBytes);
    // 重新连接信号和槽
    connect(m_localFileDriver, &LocalFileDriver::haveDataToRead, this, &EcgPaintWidget::onProcessEcgData);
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

void EcgPaintWidget::onSetEcgAmpParam(int mixEcgData)
{
    m_ampParam = (mixEcgData >> 16) & 0xffff;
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

    QPen gridPen(QColor(128, 128, 128), 0.5);
    QPen tickPen(QColor(255, 255, 0), 2);

    int timeGridSpacing = static_cast<int>(m_timeMsPerGridX * (width * 1.0 / m_viewSpanNumberValue));
    int x;
    for (x = 0; x < width; x += timeGridSpacing) 
    {
        painter.setPen(gridPen);
        painter.drawLine(x, 0, x, height);
        if (!(x % 100))
        {
            painter.setPen(tickPen);
            painter.drawLine(x, centerY, x, centerY - 4);
            painter.drawText(x + 2, centerY + 12, QString::number(x * m_intervalTimeMs));
        }
    }

    if (QString::number((x - timeGridSpacing) * m_intervalTimeMs) != \
        QString::number(width * m_intervalTimeMs))
    {
        painter.setPen(gridPen);
        painter.drawLine(width - 1, 0, width - 1, height);
        painter.setPen(tickPen);
        painter.drawLine(width - 1, centerY, width - 1, centerY - 4);
        painter.drawText(width - 20, centerY + 12, QString::number(width * m_intervalTimeMs));
    }

    painter.setPen(gridPen);
    painter.drawLine(width, 0, width, height);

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

    QPen arrowPen(QColor(255, 255, 0), 2);
    painter.setPen(arrowPen);
    painter.drawLine(0, static_cast<int>(centerY), 13, static_cast<int>(centerY));
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) - 5);
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) + 5);
    painter.drawLine(2, static_cast<int>(centerY) - 5, 2, static_cast<int>(centerY) + 5);

    QPen voltagePen(QColor(0, 255, 0), 1);
    painter.setPen(voltagePen);

    int tickLength = 10;
    double y, voltage;
    for (y = centerY - voltageGridSpacing, voltage = m_voltageMvPerGridY / (0.2f * m_voltageRangeValue); y > 0; y -= voltageGridSpacing, voltage += m_voltageMvPerGridY / (0.2f * m_voltageRangeValue))
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), "+" + QString::number(voltage, 'f', 2));
    }

    painter.drawLine(0, 1, tickLength, 1);
    painter.drawText(tickLength + 5, 10, "+" + QString::number(centerY / (voltageGridSpacing / (m_voltageMvPerGridY / (0.2f * m_voltageRangeValue))), 'f', 2));

    painter.drawLine(0, static_cast<int>(centerY), tickLength, static_cast<int>(centerY));
    painter.drawText(tickLength + 5, static_cast<int>(centerY - 2), QString::number(0));

    for (y = centerY + voltageGridSpacing, voltage = -m_voltageMvPerGridY / (0.2f * m_voltageRangeValue); y < height; y += voltageGridSpacing, voltage -= m_voltageMvPerGridY / (0.2f * m_voltageRangeValue))
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), QString::number(voltage, 'f', 2));
    }

    painter.drawLine(0, height - 1, tickLength, height - 2);
    painter.drawText(tickLength + 5, static_cast<int>(height - 1), QString::number(centerY / (voltageGridSpacing / (-m_voltageMvPerGridY / (0.2f * m_voltageRangeValue))), 'f', 2));

    /**************************绘制下标签****************************/
    painter.setFont(m_paintFont);
    // 定义文本位置和偏移量，方便调整和理解
    int baseX = width * 0.8;     // 基准X坐标
    int bottomBaseY = height - 10;     // 基准Y坐标
    int topBaseY = 15;     // 基准Y坐标

    QColor bottomLabelColor(255, 255, 255);
    QColor bottomValueColor(0, 255, 0);
    QPen bottomLabelTextPen(bottomLabelColor);
    QPen bottomValueTextPen(bottomValueColor);

    //*********************档位 伏值 时间 
    int bottomLabelOffsetX[] = { -40, 100, 240 };  // 标签的X偏移量
    int bottomValueOffsetX[] = { 0,   140, 280 };    // 数值的X偏移量
    int bottomUnitOffsetX[] = { 10,  170, 305 };    // 单位的X偏移量

    painter.fillRect(baseX + bottomLabelOffsetX[0], bottomBaseY - 15, 600, 20, Qt::darkGray);

    // 绘制标签文本
    painter.setPen(bottomLabelTextPen);
    painter.drawText(baseX + bottomLabelOffsetX[0], bottomBaseY, "放大: ");
    painter.drawText(baseX + bottomLabelOffsetX[1], bottomBaseY, "电压: ");
    painter.drawText(baseX + bottomLabelOffsetX[2], bottomBaseY, "时间: ");

    // 绘制数值文本
    painter.setPen(bottomValueTextPen);
    painter.drawText(baseX + bottomValueOffsetX[0], bottomBaseY, QString::number(m_ampParam));
    painter.drawText(baseX + bottomValueOffsetX[1], bottomBaseY, QString::number(m_voltageMvPerGridY  / (0.2f * m_voltageRangeValue), 'f', 2));
    painter.drawText(baseX + bottomValueOffsetX[2], bottomBaseY, QString::number(m_timeMsPerGridX * m_intervalTimeMs));

    // 绘制单位文本
    painter.setPen(bottomLabelTextPen);
    painter.drawText(baseX + bottomUnitOffsetX[0], bottomBaseY, " 档");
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

    double centerY = m_baseLinePosition;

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

        char max2Bit = ecgData >> 14;
        if (1 == max2Bit)
        {
            ecgData <<= 2;
            ecgData >>= 2;
        }
        else
        {
            for (int j = i + 1; j < i + m_sampleRateValue && j < m_ecgData.size(); j++)
            {
                if (1 == m_ecgData[j] >> 14)
                {
                    max2Bit = 1;
                    break;
                }
            }
        }
        double voltage = ecgData / 1000.0f;
        int y1 = m_lastDrawnY;
        int y2 = static_cast<int>(centerY - (voltage * m_voltageRangeValue * 0.2) * m_scaleFactor);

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

        if (1 == max2Bit)
        {
            waveformPainter.setPen(peakPen);
            waveformPainter.drawPoint(x2, y2 + 1);
            m_heartRate = 60000 / (m_ecgPointIndex - m_lastEcgPointIndex) / m_intervalTimeMs;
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
    int topBaseY = 15;

    QColor topLabelColor(255, 255, 255);
    QColor topValueColor(243, 197, 12);
    QPen topLabelTextPen(topLabelColor);
    QPen topValueTextPen(topValueColor);

    int topLabelOffsetX[] = { -40, 100, 240 };
    int topValueOffsetX[] = { -6, 140, 290 };
    int topUnitOffsetX[] = { 10, 190, 325 };

    painter.fillRect(baseX + topLabelOffsetX[0], topBaseY - 15, 600, 20, Qt::darkGray);
    painter.setPen(topLabelTextPen);
    painter.drawText(baseX + topLabelOffsetX[0], topBaseY, "心率: ");
    painter.drawText(baseX + topLabelOffsetX[1], topBaseY, "数量: ");
    painter.drawText(baseX + topLabelOffsetX[2], topBaseY, "当前值: ");

    painter.setPen(topValueTextPen);
    painter.drawText(baseX + topValueOffsetX[0], topBaseY, QString::number(m_heartRate));
    painter.drawText(baseX + topValueOffsetX[1], topBaseY, QString::number(m_drawnNumber));
    painter.drawText(baseX + topValueOffsetX[2], topBaseY, QString::number(m_ecgData.last() / 1000.0f, 'f', 1));
    /**************************绘制上标签****************************/
}