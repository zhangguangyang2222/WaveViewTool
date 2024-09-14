#include "ecgpaintwidget.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QDebug>
#include <QFileDialog>
#include "paramwidget.h"

EcgPaintWidget::EcgPaintWidget(QWidget* parent)
    : QWidget(parent), m_currentPaintIndex(0), m_bufferOffset(0), m_lastDrawnX(0)
{
    setAcceptDrops(true);

    m_isPauseDrawn = false;
    m_lastDrawnY = 0;
    m_drawTimer = new QTimer(this);
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_flowSpeedValue = ecgParam.ecg_flow_speed;
    m_voltageRangeValue = ecgParam.voltage_range;
    m_viewSpanNumberValue = ecgParam.view_span_number;
    m_drawTimer->setInterval(100 - m_flowSpeedValue);
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;

    setFixedWidth(m_viewSpanNumberValue);

    connect(m_drawTimer, &QTimer::timeout, this, &EcgPaintWidget::updateWaveform);
}

EcgPaintWidget::~EcgPaintWidget()
{
    if (m_drawTimer)
    {
        if (m_drawTimer->isActive())
        {
            m_drawTimer->stop();
        }

        delete m_drawTimer;
        m_drawTimer = nullptr;
    }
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
        m_ecgData.append(data);

        if (!m_drawTimer->isActive())
        {
            m_drawTimer->start();
        }
    }
}

void EcgPaintWidget::onStopReceiveEcg()
{
    qDebug() << "call onStopReceiveEcg";
    qDebug() << "m_ecgData total size:" << m_ecgData.size();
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


void EcgPaintWidget::updateWaveform()
{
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

void EcgPaintWidget::updateGrid()
{
    m_gridPixmap = QPixmap(this->size());
    m_gridPixmap.fill(Qt::black);

    QPainter painter(&m_gridPixmap);

    int width = this->width();
    int height = this->height();

    double dataRange = m_maxVoltage;
    double scaleFactor = height * 0.5 / dataRange;
    double centerY = height / 2;

    QPen gridPen(QColor(180, 180, 180), 1, Qt::DashLine);
    painter.setPen(gridPen);

    int timeGridSpacing = static_cast<int>(m_timeMsPerGridX / 3.0 * (width * 1.0 / m_viewSpanNumberValue));
    for (int x = 0; x < width; x += timeGridSpacing) 
    {
        painter.drawLine(x, 0, x, height);
    }

    double voltageGridSpacing = m_voltageMvPerGridY * scaleFactor;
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
    if (m_ecgData.empty())
    {
        return;
    }

    QPainter painter(this);
    painter.drawPixmap(0, 0, m_gridPixmap);

    QPainter waveformPainter(&m_waveformBuffer);
    waveformPainter.setPen(QPen(QColor(2, 225, 215), 1.5));

    int width = this->width();
    int height = this->height();

    double dataRange = m_maxVoltage;
    double scaleFactor = height * 0.5 / dataRange;
    double centerY = height / 2;

    int x1 = m_lastDrawnX;
    int x2 = (m_lastDrawnX + 1) % width;

    int index = m_currentPaintIndex;
    int nextIndex = m_currentPaintIndex + 1;

    double voltage = m_ecgData[index];
    int y1 = m_lastDrawnY;
    int y2 = static_cast<int>(centerY - (voltage * m_voltageRangeValue * 0.2) * scaleFactor);

    waveformPainter.drawLine(x1, y1, x2, y2);

    m_lastDrawnX = x2;
    m_lastDrawnY = y2;
    m_currentPaintIndex = nextIndex;

    if (m_lastDrawnX >= width - 1)
    {
        m_lastDrawnX = 0;
        m_waveformBuffer.fill(Qt::transparent);
    }

    painter.drawPixmap(0, 0, m_waveformBuffer);

    QFont font = painter.font();
    font.setPointSize(10);
    font.setWeight(QFont::Bold);
    painter.setFont(font);

    QPen currentTextPen(QColor(243, 197, 12));
    painter.setPen(currentTextPen);

    painter.fillRect(width * 0.8 + 200, 0, 180, 20, Qt::black);
    painter.drawText(width * 0.8 + 200, 15, "当前值: " + QString::number(voltage, 'f', 1) + " mV");

    QPen ytextPen(QColor(2, 225, 215));
    painter.setPen(ytextPen);
    painter.drawText(width * 0.8, height - 15, "电压: " + QString::number(m_voltageMvPerGridY) + "mV");

    QPen xtextPen(QColor(255, 255, 255));
    painter.setPen(xtextPen);
    painter.drawText(width * 0.8 + 200, height - 15, "时间: " + QString::number(m_timeMsPerGridX) + "ms");

    if (!(index % 200))
    {
        emit updateBytes(index);
    }
}