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
    
    m_drawTimer = new QTimer(this);
    EcgParam ecgParam = ParamWidget::getEcgParam();
    m_flowSpeedValue = ecgParam.ecg_flow_speed;
    m_voltageRangeValue = ecgParam.voltage_range;
    m_viewSpanNumberValue = ecgParam.view_span_number;
    m_drawTimer->setInterval(100 - m_flowSpeedValue);
    m_voltageMvPerGridY = ecgParam.ecg_voltage_per_grid;
    m_maxVoltage = ecgParam.ecg_max_voltage;
    m_timeMsPerGridX = ecgParam.ecg_time_per_grid;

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

void EcgPaintWidget::onSetFlowSpeed(int value)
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
    m_drawTimer->stop(); 
    m_ecgData.clear(); 
    repaint();
}

void EcgPaintWidget::onProcessEcgData(QVector<short> data)
{
    if (data.size() > 0) // 只有在有新数据添加时才启动定时器
    {
        m_ecgData.append(data);

        if (m_ecgData.size() < 1500)
        {
            return;
        }

        m_passBuffer = QPixmap(this->size());  // 创建与窗口大小相同的缓存区
        m_passBuffer.fill(QColor(30, 30, 30));          // 初始化为黑色背景

        // 数据更新后启动定时器
        if (!m_drawTimer->isActive())
        {
            m_drawTimer->start();
        }

        qDebug() << "m_ecgData total size:" << m_ecgData.size();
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
    // 在这里添加加载文件的代码
    qDebug() << "加载文件：" << fileName;
    onLoadEcgData(fileName);
}

void EcgPaintWidget::onLoadEcgData(QString& fileName)
{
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

    QTextStream in(&file);
    while (!in.atEnd())
    {
        QString line = in.readLine();
        bool ok;
        short value = line.toShort(&ok);
        if (ok)
        {
            m_ecgData.append(value / 1.2412);
        }
    }

    file.close();

    onProcessEcgData(m_ecgData);
}


void EcgPaintWidget::updateWaveform()
{
    // 蛇头前进：每次移动一个单位
    m_currentPaintIndex = (m_currentPaintIndex + 1) % m_ecgData.size();

    // 触发重新绘制
    repaint();
}

void EcgPaintWidget::onSetVoltageMvPerGridY(QString value)
{
    m_voltageMvPerGridY = value.toDouble();
}

void EcgPaintWidget::onSetTimeMsPerGridX(QString value)
{
    m_timeMsPerGridX = value.toDouble();
}

void EcgPaintWidget::onSetMaxVoltage(QString value)
{
    m_maxVoltage = value.toDouble();
}

void EcgPaintWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    if (m_ecgData.empty())
    {
        return;
    }

    QPainter painter(this);

    // 绘制缓存区内容（蛇身和蛇尾）
    painter.drawPixmap(0, 0, m_passBuffer);

    int width = this->width();
    int height = this->height();

    double dataRange = m_maxVoltage;

    // 缩放比例，将心电图数据的范围映射到窗口高度的 80%
    double scaleFactor = height * 0.5 / dataRange;
    double centerY = height / 2;

    // 绘制横轴（时间）和竖轴（电压）网格线
    QPen gridPen(QColor(180, 180, 180), 1, Qt::DashLine); // 灰色虚线
    painter.setPen(gridPen);

    // 直接使用 m_viewSpanNumberValue 计算横轴网格间隔，每400ms一格
    int timeGridSpacing = static_cast<int>(m_timeMsPerGridX / 3.7 * (width * 1.0 / m_viewSpanNumberValue));
    for (int x = 0; x < width; x += timeGridSpacing) {
        painter.drawLine(x, 0, x, height);
    }

    // 绘制竖轴的贯穿虚线，100mv一格
    double voltageGridSpacing = m_voltageMvPerGridY * scaleFactor;
    for (double y = centerY; y > 0; y -= voltageGridSpacing) 
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));  // 绘制竖轴的贯穿虚线
    }
    for (double y = centerY; y < height; y += voltageGridSpacing) 
    {
        painter.drawLine(0, static_cast<int>(y), width, static_cast<int>(y));  // 绘制竖轴的贯穿虚线
    }

    // 绘制短绿色刻度线和电压值
    QPen voltagePen(QColor(0, 255, 0), 1, Qt::SolidLine);  // 绿色实线
    painter.setPen(voltagePen);

    int tickLength = 10;  // 刻度线长度

    // 从中心往上绘制绿色刻度线和电压值
    for (double y = centerY, voltage = 0; y > 0; y -= voltageGridSpacing, voltage += m_voltageMvPerGridY) 
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));  // 画短刻度线
        painter.drawText(tickLength + 5, static_cast<int>(y-2), QString::number(voltage) + " mV");  // 标注电压值
    }

    // 从中心往下绘制绿色刻度线和电压值
    for (double y = centerY, voltage = 0; y < height; y += voltageGridSpacing, voltage -= m_voltageMvPerGridY) 
    {
        painter.drawLine(0, static_cast<int>(y), tickLength, static_cast<int>(y));  // 画短刻度线
        painter.drawText(tickLength + 5, static_cast<int>(y-2), QString::number(voltage) + " mV");  // 标注电压值
    }

    // 绘制基准线（黄色）
    QPen baselinePen(QColor(255, 255, 0), 2);  // 黄色，线宽2
    painter.setPen(baselinePen);
    painter.drawLine(0, static_cast<int>(centerY), width, static_cast<int>(centerY));

    // 绘制中心线的箭头
    QPen arrowPen(QColor(255, 255, 0), 2);  // 设置箭头颜色和宽度
    painter.setPen(arrowPen);
    // 绘制箭头主线（向右）
    painter.drawLine(0, static_cast<int>(centerY), 13, static_cast<int>(centerY));  // 箭头主线

    // 绘制箭头头部（两条短线）
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) - 5);  // 左上角的短线
    painter.drawLine(13, static_cast<int>(centerY), 2, static_cast<int>(centerY) + 5);  // 左下角的短线
    painter.drawLine(2, static_cast<int>(centerY) - 5, 2, static_cast<int>(centerY) + 5);


    // 只更新蛇头，绘制最新一段波形
    QPainter bufferPainter(&m_passBuffer);
    bufferPainter.setPen(QPen(QColor(2, 225, 215), 1.5));  // 设置波形颜色和粗细

    int x1 = m_lastDrawnX;  // 上次绘制的位置
    int x2 = (m_lastDrawnX + 1) % width;

    int index = m_currentPaintIndex % m_ecgData.size();
    int nextIndex = (m_currentPaintIndex + 1) % m_ecgData.size();

    // 计算电压值（单位为mV）并映射到屏幕坐标
    double voltage1 = m_ecgData[index];
    double voltage2 = m_ecgData[nextIndex];
    int y1 = static_cast<int>(centerY - (voltage1) * scaleFactor);
    int y2 = static_cast<int>(centerY - (voltage2) * scaleFactor);

    // 绘制蛇头部分（最新的数据）
    bufferPainter.drawLine(x1, y1, x2, y2);

    m_lastDrawnX = x2;
    m_currentPaintIndex = nextIndex;

    // 设置字体
    QFont font = painter.font();
    font.setPointSize(14);  // 设置字体大小
    font.setWeight(QFont::Bold);  // 设置文字为粗体
    painter.setFont(font);

    // 设置当前值文字颜色
    QPen currentTextPen(QColor(243, 197, 12));
    painter.setPen(currentTextPen);

    // 在绘制文本之前，清空旧文本的区域
    bufferPainter.fillRect(width * 0.8 + 200, 0, 200, 30, Qt::black);  // 清除旧文本区域

    // 然后绘制新文本
    bufferPainter.drawText(width * 0.8 + 200, 15, "当前值: " + QString::number(voltage1, 'f', 1) + " mV");


    // 设置电压文字颜色
    QPen ytextPen(QColor(2, 225, 215));
    painter.setPen(ytextPen);
    painter.drawText(width * 0.8, height - 15, "电压: " + QString::number(m_voltageMvPerGridY) + "mV");

    // 设置时间文字颜色
    QPen xtextPen(QColor(255, 255, 255));
    painter.setPen(xtextPen);
    painter.drawText(width * 0.8 + 200, height - 15, "时间: " + QString::number(m_timeMsPerGridX) + "ms");

    // 当蛇头走到最右边时，回到最左边
    if (m_lastDrawnX >= width - 1)
    {
        m_lastDrawnX = 0;
        m_passBuffer.fill(Qt::black);  // 清除缓冲区内容，准备下一次循环绘制
    }
}



#if 0
void EcgPaintWidget::paintEvent(QPaintEvent* event)
{
    QPainter painter(this);
    int w = width();
    int h = height();
    float scale = h / 0x0175 * 0.3 * m_voltageRange->value() * 0.06;

    int offset = 400;

    // 定义绘制的固定宽度
    int drawWidth = m_viewSpanEdit->value();

    if (m_ecgData.size() > 1 && m_drawIndex + drawWidth < m_ecgData.size())
    {
        int minSampleData = (m_ecgData[1] + m_ecgData[1]) / 2 * 0.9;
        double dx = w / (drawWidth - 1);

        // 设置线条颜色为蓝色，线条宽度为3
        QPen linePen(Qt::black);
        linePen.setWidth(2);
        painter.setPen(linePen);

        for (int i = m_drawIndex + 1; i <= m_drawIndex + drawWidth; ++i)
        {
            // 计算当前点和上一个点的位置
            int x1 = (i - m_drawIndex - 1) * dx;
            int y1 = h - (scale * (m_ecgData[i - 1] - minSampleData) + offset); // 修改这一行
            int x2 = (i - m_drawIndex) * dx;
            int y2 = h - (scale * (m_ecgData[i] - minSampleData) + offset); // 修改这一行

            // 绘制从上一个点到当前点的线段
            painter.drawLine(x1, y1, x2, y2);
            //qDebug() << "pos:" << "x1:" << x1 << "y1:" << y1 << "x2:" << x2 << "y2:" << y2;
        }

        // 设置点的颜色为红色，点的大小为5
        QPen pointPen(Qt::black);
        pointPen.setWidth(2);
        painter.setPen(pointPen);

        for (int i = m_drawIndex + 1; i <= m_drawIndex + drawWidth; ++i)
        {
            int x = (i - m_drawIndex - 1) * dx;
            int y = h - (scale * (m_ecgData[i - 1] - minSampleData) + offset); // 修改这一行
            painter.drawPoint(x, y);
        }

        int curVal = m_ecgData[m_drawIndex];

        // 设置文字颜色为黑色
        QPen textPen(Qt::darkBlue);
        painter.setPen(textPen);

        // 在图上标出最大值和最小值
        painter.drawText(0, h - (scale * (curVal - minSampleData) + offset) - 100, "当前值: 0x" + QString::number(curVal, 16)); // 修改这一行

        m_countLabel->setText(QString::number(m_drawIndex + drawWidth));
    }
}
#endif

#if 0
void EcgPaintWidget::paintEvent(QPaintEvent* event)
{
    QPainter painter(this);
    float scale = ECG_MV_MAP_TO_PIXEL / m_voltageRange->value();
    float w = width();
    float h = height() * WINDOW_HEIGHT_SCALE;
    int drawWidth = m_viewSpanEdit->value();
    float gridNumber = DEFAULT_GRID_NUMBER / scale / m_scaleValue;
    float pixelNumPerGrid = 80;
    float pixelPerVoltage = ECG_MV_MAP_TO_PIXEL * m_scaleValue;
    float voltagePerGrid = pixelNumPerGrid / m_scaleValue / ECG_MV_MAP_TO_PIXEL;

    QPen gridPen(Qt::black);
    gridPen.setStyle(Qt::DashLine);
    gridPen.setWidth(1);
    QPen greenPen(Qt::green);
    greenPen.setStyle(Qt::SolidLine);
    greenPen.setWidth(2);
    painter.setRenderHint(QPainter::Antialiasing, false);
    for (int i = 0; i < h; i++)
    {
        int y = (h - i * pixelNumPerGrid);
        painter.setPen(gridPen);
        painter.drawLine(0, y, w, y);
        float voltage = i * voltagePerGrid;
        painter.setPen(greenPen);

        painter.drawLine(0, y, 3, y);
        painter.drawText(6, y + 10, QString::number(voltage, 'f', 2));
    }

    painter.setRenderHint(QPainter::Antialiasing);
    if (m_ecgData.size() > 1 && m_drawIndex + drawWidth < m_ecgData.size())
    {
        double dx = w / (drawWidth - 1);
        for (int i = m_drawIndex + 1; i <= m_drawIndex + drawWidth; ++i)
        {
            float x1 = (i - m_drawIndex - 1) * dx;
            float y1 = (h - m_ecgData[m_drawIndex * 2 + drawWidth + 1 - i] / 1000.0f * pixelPerVoltage);
            float x2 = (i - m_drawIndex) * dx;
            float y2 = (h - m_ecgData[m_drawIndex * 2 + drawWidth - i] / 1000.0f * pixelPerVoltage);

            QLineF linef(x1, y1, x2, y2);

            QPen linePen(Qt::black);
            linePen.setWidth(3);
            painter.setPen(linePen);
            painter.drawLine(linef);
        }

        float curVal = m_ecgData[m_drawIndex] / 1000.0f;

        QPen textPen(Qt::white);
        textPen.setWidth(1);
        painter.setPen(textPen);

        painter.drawText(w - 120, height() - 10, tr("Current Data:") + QString::number(curVal) + "mV");
        painter.drawText(w - 240, height() - 10, tr("Sensitivity:") + QString::number(voltagePerGrid, 'f', 2) + "mV");
        painter.drawText(w - 330, height() - 10, tr("Number:") + QString::number(m_drawIndex + drawWidth));
    }
}
#endif