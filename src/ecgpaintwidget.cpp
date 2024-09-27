#include "ecgpaintwidget.h"
#include <QDebug>
#include <QFileDialog>
#include "paramwidget.h"

EcgPaintWidget::EcgPaintWidget(QWidget* parent)
    : QWidget(parent), m_currentPaintIndex(0), m_bufferOffset(0), m_lastDrawnX(0)
{
    setAcceptDrops(true);
    m_paintFont = QPainter().font();
    m_paintFont.setPointSize(10);
    m_paintFont.setWeight(QFont::Bold);
    m_isPauseDrawn = false;
    m_lastDrawnY = 0;
    m_baseLinePosition = ECG_PAINT_RECT_HEIGHT / 2;
    m_drawTimer = new QTimer(this);
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_flowSpeedValue = ecgParam.ecg_flow_speed;
    m_voltageRangeValue = ecgParam.voltage_range;
    m_viewSpanNumberValue = ecgParam.view_span_number;
    m_drawTimer->setInterval(100 - m_flowSpeedValue);
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;
    m_intervalTimeUs = ecgParam.ecg_interval_time;
    setFixedWidth(m_viewSpanNumberValue);
    connect(m_drawTimer, &QTimer::timeout, this, &EcgPaintWidget::onUpdateWaveform);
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
    m_drawTimer->setInterval(100 - m_flowSpeedValue);
}


void EcgPaintWidget::onResetReceive()
{
    m_drawIndex = 0;
    m_currentPaintIndex = 0;
    m_drawTimer->stop(); 
    m_ecgData.clear(); 
    m_passBuffer = QPixmap(this->size());
    m_passBuffer.fill(QColor(0, 0, 0));
    updateGrid();
    repaint();
}

void EcgPaintWidget::onPauseDrawn(bool on)
{
    m_isPauseDrawn = !m_isPauseDrawn;

    if (m_ecgData.size() > 0)
    {
        if (on)
        {
            if (!m_drawTimer->isActive())
            {
                m_drawTimer->start();
            }
        }
        else
        {
            if (m_drawTimer->isActive())
            {
                m_drawTimer->stop();
            }
        }
    }
}

void EcgPaintWidget::onProcessEcgData(const QVector<short> data)
{
    if (data.size() > 0)
    {
        qInfo() << "EcgPaintWidget|new data buffer size: " << data.size();

        // 互斥锁保护 m_ecgData
        QMutexLocker locker(&m_dataMutex);
        m_ecgData.append(data);  // 将新数据添加到缓冲区

        // 数据到达后立即请求重绘
        update();  // 触发 paintEvent()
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
    qDebug() << "加载文件：" << fileName;

    m_ecgData.clear();

    QVector<short> m_ecgData;
    if (fileName.isEmpty())
    {
        return;
    }
    
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qCritical() << "Unable to open file" << fileName;
        return;
    }

    updateGrid();
    m_passBuffer = QPixmap(this->size());
    m_passBuffer.fill(QColor(0, 0, 0));

    QTextStream in(&file);
    while (!in.atEnd())
    {
        QString line = in.readLine();
        bool ok;
        short value = line.toShort(&ok);
        if (ok)
        {
            m_ecgData.append(value);
        }
    }

    file.close();

    onProcessEcgData(m_ecgData);
}


void EcgPaintWidget::onUpdateWaveform()
{
    if (m_isPauseDrawn)
    {
        return;
    }
    if (m_currentPaintIndex >= m_ecgData.size() - 1)
    {
        m_currentPaintIndex = 0;
        emit updateBytes(m_ecgData.size());
        if (m_drawTimer->isActive())
        {
            m_drawTimer->stop();
        }
        return;
    }
    else
    {
        m_currentPaintIndex = m_currentPaintIndex + 1;
        repaint();
    }
}

void EcgPaintWidget::onSetVoltageMvPerGridY(QString value)
{
    m_voltageMvPerGridY = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetTimeMsPerGridX(QString value)
{
    m_timeMsPerGridX = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetMaxVoltage(QString value)
{
    m_maxVoltage = value.toDouble();
    updateGrid();
}

void EcgPaintWidget::onSetBaseLine(int value)
{
    m_baseLinePosition = ECG_PAINT_RECT_HEIGHT - value;
    updateGrid();
}

void EcgPaintWidget::updateGrid()
{
    m_gridPixmap = QPixmap(this->size());
    m_gridPixmap.fill(Qt::black);

    QPainter painter(&m_gridPixmap);

    int width = this->width();
    int height = this->height();

    m_scaleFactor = height * 0.5 / m_maxVoltage;
    double centerY = m_baseLinePosition;

    QPen gridPen(QColor(180, 180, 180), 1, Qt::DashLine);
    painter.setPen(gridPen);

    int timeGridSpacing = static_cast<int>(m_timeMsPerGridX / (m_intervalTimeUs / 1000.0f) * (width * 1.0 / m_viewSpanNumberValue));
    for (int x = 0; x < width; x += timeGridSpacing) 
    {
        painter.drawLine(x, 0, x, height);
    }

    double voltageGridSpacing = m_voltageMvPerGridY * m_scaleFactor;
    for (double y = centerY; y > 0; y -= voltageGridSpacing)
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));
    }
    for (double y = centerY; y < height; y += voltageGridSpacing)
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));
    }

    QPen baselinePen(QColor(255, 255, 0), 2);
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
    for (double y = centerY, voltage = 0; y > 0; y -= voltageGridSpacing, voltage += m_voltageMvPerGridY)
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), QString::number(voltage) + " mV");
    }

    for (double y = centerY, voltage = 0; y < height; y += voltageGridSpacing, voltage -= m_voltageMvPerGridY)
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));
        painter.drawText(tickLength + 5, static_cast<int>(y - 2), QString::number(voltage) + " mV");
    }

    m_waveformBuffer = QPixmap(this->size());
    m_waveformBuffer.fill(Qt::transparent);
}

void EcgPaintWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QMutexLocker locker(&m_dataMutex);  // 锁定互斥锁，防止 m_ecgData 被其他线程修改

    if (m_ecgData.empty())
    {
        return;  // 如果没有数据，返回
    }

    QPainter painter(this);
    painter.drawPixmap(0, 0, m_gridPixmap);  // 绘制背景网格

    QPainter waveformPainter(&m_waveformBuffer);
    waveformPainter.setPen(QPen(QColor(2, 225, 215), 1.5));  // 设置画笔颜色

    int width = this->width();
    int height = this->height();

    double centerY = m_baseLinePosition;  // 获取基线的垂直位置

    // 设置初始点
    int x1 = m_lastDrawnX;
    int x2 = (m_lastDrawnX + 1) % width;  // x 坐标循环使用屏幕宽度

    // 从数据缓冲区中读取数据并绘制
    for (int i = m_currentPaintIndex; i < m_ecgData.size(); ++i)
    {
        double voltage = m_ecgData[i];  // 获取电压数据
        int y1 = m_lastDrawnY;
        int y2 = static_cast<int>(centerY - (voltage * m_voltageRangeValue * 0.2) * m_scaleFactor);  // 计算 y 坐标

        // 绘制心电图线条
        waveformPainter.drawLine(x1, y1, x2, y2);

        // 更新下一个点的坐标
        x1 = x2;
        x2 = (x2 + 1) % width;

        m_lastDrawnY = y2;
        m_lastDrawnX = x2;

        // 如果到达屏幕右边缘，则清空波形缓冲区并从左侧重新开始绘制
        if (x2 == 0)
        {
            m_waveformBuffer.fill(Qt::transparent);  // 清空缓冲区
        }
    }

    // 更新当前绘制索引
    m_currentPaintIndex = m_ecgData.size();

    // 将缓冲区的波形绘制到屏幕上
    painter.drawPixmap(0, 0, m_waveformBuffer);

    // 显示当前电压和时间信息
    painter.setFont(m_paintFont);

    QPen currentTextPen(QColor(243, 197, 12));
    painter.setPen(currentTextPen);

    painter.fillRect(width * 0.8 + 200, 0, 180, 20, Qt::black);
    painter.drawText(width * 0.8 + 200, 15, "当前值: " + QString::number(m_ecgData.last(), 'f', 1) + " mV");

    QPen ytextPen(QColor(2, 225, 215));
    painter.setPen(ytextPen);
    painter.drawText(width * 0.8 + 100, height - 10, "电压: " + QString::number(m_voltageMvPerGridY) + "mV");

    QPen xtextPen(QColor(255, 255, 255));
    painter.setPen(xtextPen);
    painter.drawText(width * 0.8 + 240, height - 10, "时间: " + QString::number(m_timeMsPerGridX) + "ms");
}