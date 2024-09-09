#include "mainwidget.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QDebug>
#include <QFileDialog>
#include <QHBoxLayout>
#include "windows.h"

MainWidget::MainWidget(QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    //setStyleSheet("background-color: black");
    /*********************************************************************************/
    this->setWindowTitle("实时心电数据");
    qDebug("mainthread, current thread: %p", QThread::currentThread());
    isSerialOpen = false;
    passEcgData.clear();

    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    this->resize(screenGeometry.width() * 0.98, screenGeometry.height() * 0.86);
    this->move((screenGeometry.width() - this->width()) / 2, (screenGeometry.height() - this->height()) / 2 - 20);

    QHBoxLayout* loadLayout = new QHBoxLayout();
    // 创建串口配置选项
    comBox = new QComboBox(this);
    foreach(const QSerialPortInfo & info, QSerialPortInfo::availablePorts())
    {
        comBox->addItem(info.portName());
    }

    // 创建连接/停止按钮
    connectButton = new QPushButton("连接", this);
    disconnectButton = new QPushButton("断开", this);
    m_startReceive = new QPushButton("开始接收"); 
    m_ecgFlowSpeed = new QSlider(Qt::Horizontal);
    m_ecgFlowSpeed->setMaximumWidth(200);
    m_ecgFlowSpeed->setMinimum(5);
    m_ecgFlowSpeed->setMaximum(1004);
    m_ecgFlowSpeed->setValue(900);


    m_voltageRange = new QSlider(Qt::Horizontal);
    m_voltageRange->setMaximumWidth(200);
    m_voltageRange->setMinimum(1);
    m_voltageRange->setMaximum(20);
    m_voltageRange->setValue(2);

    m_countLabel = new QLabel();

    m_viewSpanEdit = new QSlider(Qt::Horizontal);
    m_viewSpanEdit->setMaximumWidth(200);
    m_viewSpanEdit->setMinimum(100);
    m_viewSpanEdit->setMaximum(1800);
    m_viewSpanEdit->setValue(1500);
    
    m_saveSwitch = new QSlider(Qt::Horizontal);
    m_saveSwitch->setMaximumWidth(40);
    m_saveSwitch->setMinimum(0);
    m_saveSwitch->setMaximum(1);
    m_saveSwitch->setValue(0);

    loadLayout->addStretch();
    loadLayout->addWidget(comBox);
    loadLayout->addWidget(connectButton);
    loadLayout->addWidget(m_startReceive);
    loadLayout->addWidget(disconnectButton);
    loadLayout->addStretch();

    m_ecgModule = new DeviceDriver();
    QVBoxLayout* vlayout = new QVBoxLayout();
    vlayout->addStretch();
    vlayout->addWidget(new QLabel("字节数"));
    vlayout->addWidget(m_countLabel);
    vlayout->addWidget(new QLabel("显示数量"));
    vlayout->addWidget(m_viewSpanEdit);
    vlayout->addWidget(new QLabel("流速"));
    vlayout->addWidget(m_ecgFlowSpeed);
    vlayout->addWidget(new QLabel("伏值"));
    vlayout->addWidget(m_voltageRange);
    vlayout->addWidget(new QLabel("保存"));
    vlayout->addWidget(m_saveSwitch);
    vlayout->addLayout(loadLayout);
    this->setLayout(vlayout);

    m_ecgThread = new QThread();
    m_ecgModule->moveToThread(m_ecgThread);

    connect(m_ecgThread, &QThread::finished, this, &QObject::deleteLater);
    connect(connectButton, &QPushButton::clicked, m_ecgModule, &DeviceDriver::openSerialPort);
    connect(connectButton, &QPushButton::clicked, this, &MainWidget::onSetPortName);
    connect(disconnectButton, &QPushButton::clicked, m_ecgModule, &DeviceDriver::closeSerialPort);
    connect(m_startReceive, &QPushButton::clicked, m_ecgModule, &DeviceDriver::onStartReceive);
    connect(m_startReceive, &QPushButton::clicked, [=] {m_countLabel->clear(); m_drawIndex = 0; m_drawTimer->stop(); repaint(); });
    
    m_ecgThread->start();

    connect(m_ecgModule, &DeviceDriver::haveEcgDataInSerialPort, this, &MainWidget::onProcessEcgData);
    connect(m_ecgModule, &DeviceDriver::ecgStopGenerate, this, &MainWidget::onStopReceiveEcg);
    connect(m_saveSwitch, &QSlider::valueChanged, m_ecgModule, &DeviceDriver::onSetSaveStatus);

    m_drawTimer = new QTimer(this);
    m_drawTimer->setInterval(1005 - 900);
    connect(m_drawTimer, &QTimer::timeout, this, &MainWidget::drawNextPoint);
    connect(m_ecgFlowSpeed, &QSlider::valueChanged, this, &MainWidget::onSetFlowSpeed);

    connect(m_viewSpanEdit, &QSlider::valueChanged, this, &MainWidget::onSetViewSpan);
    
    this->setStyleSheet("background-color: white");
}

MainWidget::~MainWidget()
{
    m_ecgModule->closeSerialPort();
    m_ecgThread->quit();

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

void MainWidget::onSetPortName()
{
    m_ecgModule->setPortName(comBox->currentText());
}

void MainWidget::onSetFlowSpeed(int value)
{
    m_drawTimer->setInterval(1005 - value);
}

void MainWidget::onSetViewSpan(int value)
{
    m_drawIndex = 0;
    //if (m_viewSpanEdit->value() > m_ecgData.size() - 10)
    //{
    //    m_viewSpanEdit->setValue(m_ecgData.size() - 10);
    //} 
    repaint();
}

void MainWidget::drawNextPoint()
{
    if (m_ecgData.isEmpty())
    {
        return;
    }
    if (m_drawIndex < m_ecgData.size() - 1)
    {
        // 绘制逻辑...

        // 递增绘制索引
        m_drawIndex += 10;
        if (m_drawIndex > m_ecgData.size() - 1)
        {
            m_drawIndex = m_ecgData.size() - 1;
        }

        passEcgData.clear();
        for (int i = m_drawIndex-10; i < m_drawIndex; ++i)
        {
            passEcgData.append(m_ecgData[i]);
        }
        emit sendEcgData(passEcgData);

        // 更新界面
        repaint();
    }
    else
    {
        // 数据绘制完成，停止定时器
        m_drawTimer->stop();
    }
}

void MainWidget::onStopReceiveEcg()
{
    //if (m_drawTimer->isActive())
    //{
    //    m_drawTimer->stop();
    //}
    qDebug() << "call onStopReceiveEcg";
    qDebug() << "m_ecgData total size:" << m_ecgData.size();
}


void MainWidget::onProcessEcgData(QVector<short> data)
{
    if (data.size() > 0) // 只有在有新数据添加时才启动定时器
    {
        m_ecgData.append(data);
        
        if (m_ecgData.size() < 1500)
        {
            return;
        }
        // 数据更新后启动定时器
        if (!m_drawTimer->isActive())
        {
            m_drawTimer->start();
        }

        qDebug() << "m_ecgData total size:" << m_ecgData.size();
    }
}

void MainWidget::dragEnterEvent(QDragEnterEvent* event)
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

void MainWidget::dropEvent(QDropEvent* event)
{
    QList<QUrl> urlList = event->mimeData()->urls();
    QString fileName = urlList.at(0).toLocalFile();
    // 在这里添加加载文件的代码
    qDebug() << "加载文件：" << fileName;
    onLoadEcgData(fileName);
}

void MainWidget::onLoadEcgData(QString& fileName)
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
            m_ecgData.append(value);
        }
    }

    file.close();

    onProcessEcgData(m_ecgData);
}

#if 0
void MainWidget::paintEvent(QPaintEvent* event)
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

#if 1
void MainWidget::paintEvent(QPaintEvent* event)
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