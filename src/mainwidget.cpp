#include "mainwidget.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>

MainWidget::MainWidget(QWidget* parent)
    : QWidget(parent)
{
    m_paramWidget = NULL;
    m_receiveBytes = m_drawnBytes = 0;
    m_ecgDriver = new DeviceDriver();

    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    this->resize(ParamWidget::getEcgParam().view_span_number + 60, screenGeometry.height() * 0.8);
    this->move((screenGeometry.width() - this->width()) / 2, (screenGeometry.height() - this->height()) / 2 - 80);

    setFixedWidth(ParamWidget::getEcgParam().view_span_number + 60);

    m_ecgPaintWidget = new EcgPaintWidget(this);
    m_baseLineSlider = new QSlider(Qt::Vertical);
    m_baseLineSlider->setMinimum(1);
    m_baseLineSlider->setMaximum(ECG_PAINT_RECT_HEIGHT);
    m_baseLineSlider->setValue(ECG_PAINT_RECT_HEIGHT / 2);
    m_baseLineSlider->setStyleSheet(
        "QSlider::groove:vertical {"
        "    background: rgb(0, 147, 73);"
        "    width: 12px;"
        "}"
        "QSlider::handle:vertical {"
        "    background: yellow;"
        "    border: 1px solid #5c5c5c;"
        "    height: 20px;"
        "    margin: -5px 0;"
        "    border-radius: 3px;"
        "}"
    );

    m_comBox = new QComboBox(this);
    m_comBox->setFixedSize(70, 20);
    m_comBox->setStyleSheet("background-color: gray");
    foreach(const QSerialPortInfo & info, QSerialPortInfo::availablePorts())
    {
        m_comBox->addItem(info.portName());
    }

    m_connectButton = new QPushButton("连接");
    m_pauseButton = new QPushButton("暂停");
    m_disconnectButton = new QPushButton("断开");
    m_startReceive = new QPushButton("开始接收");
    m_configParamButton = new QPushButton("参数配置");

    m_pauseButton->setObjectName("暂停");

    QVBoxLayout* labelLayout = new QVBoxLayout();
    m_receiveByteNumber = new QLabel();
    m_DrawnByteNumber = new QLabel();
    labelLayout->addWidget(m_receiveByteNumber);
    labelLayout->addWidget(m_DrawnByteNumber);

    QHBoxLayout* hLayout = new QHBoxLayout();
    hLayout->addStretch();
    hLayout->addWidget(m_comBox);
    hLayout->addWidget(m_connectButton);
    hLayout->addWidget(m_startReceive);
    hLayout->addWidget(m_pauseButton);
    hLayout->addWidget(m_disconnectButton);
    hLayout->addWidget(m_configParamButton);
    hLayout->addStretch();

    QHBoxLayout* ecgLayout = new QHBoxLayout();
    m_ecgPaintWidget->setFixedHeight(ECG_PAINT_RECT_HEIGHT);
    m_baseLineSlider->setFixedHeight(ECG_PAINT_RECT_HEIGHT + 10);
    ecgLayout->addWidget(m_baseLineSlider, 1);
    ecgLayout->addWidget(m_ecgPaintWidget, 1000);
    ecgLayout->addStretch();

    QVBoxLayout* vlayout = new QVBoxLayout();
    vlayout->addLayout(ecgLayout);
    vlayout->addSpacing(20);
    vlayout->addLayout(labelLayout);
    vlayout->addSpacing(10);
    vlayout->addLayout(hLayout);
    vlayout->addSpacing(20);
    this->setLayout(vlayout);

    connect(m_connectButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::openSerialPort);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWidget::onSetPortName);
    connect(m_disconnectButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::closeSerialPort);
    connect(m_startReceive, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::onStartReceive);
    connect(this, &MainWidget::setPauseStatus, m_ecgPaintWidget, &EcgPaintWidget::onPauseDrawn);
    connect(m_pauseButton, &QPushButton::clicked, this, &MainWidget::onUpdatePauseButtonStatus);
    connect(m_baseLineSlider, &QSlider::valueChanged, m_ecgPaintWidget, &EcgPaintWidget::onSetBaseLine);
    connect(m_configParamButton, &QPushButton::clicked, this, &MainWidget::onOpenParamWidget);
    connect(m_startReceive, &QPushButton::clicked, m_ecgPaintWidget, &EcgPaintWidget::onResetReceive);
    connect(m_startReceive, &QPushButton::clicked, this, &MainWidget::onResetBytes);

    connect(m_ecgDriver, &DeviceDriver::haveEcgDataInSerialPort, m_ecgPaintWidget, &EcgPaintWidget::onProcessEcgData);
    connect(m_ecgDriver, &DeviceDriver::updateBytes, this, &MainWidget::onUpdateReceiveBytes);
    connect(m_ecgPaintWidget, &EcgPaintWidget::updateBytes, this, &MainWidget::onUpdateDrawnBytes);
}

MainWidget::~MainWidget()
{
    if (m_ecgDriver)
    {
        delete m_ecgDriver;
        m_ecgDriver = NULL;
    }
}

void MainWidget::onOpenParamWidget()
{
    if (NULL == m_paramWidget)
    {
        m_paramWidget = new ParamWidget();
        connect(m_paramWidget, &ParamWidget::saveSwitchChanged, m_ecgDriver, &DeviceDriver::onSetSaveStatus);
        connect(m_paramWidget, &ParamWidget::startEcgCapture, m_ecgDriver, &DeviceDriver::onSetEcgParam);
        connect(m_paramWidget, &ParamWidget::voltageRangeChanged, m_ecgPaintWidget, &EcgPaintWidget::onVoltageRangeChanged);
        connect(m_paramWidget, &ParamWidget::viewSpanNumberChanged, m_ecgPaintWidget, &EcgPaintWidget::onViewSpanNumberChanged);
        connect(m_paramWidget, &ParamWidget::flowSpeedChanged, m_ecgPaintWidget, &EcgPaintWidget::onFlowSpeedChanged);
        connect(m_paramWidget, &ParamWidget::finished, [this]() {m_paramWidget = NULL; });
        connect(m_paramWidget, &ParamWidget::ecgVoltagePerGrid, m_ecgPaintWidget, &EcgPaintWidget::onSetVoltageMvPerGridY);
        connect(m_paramWidget, &ParamWidget::ecgMaxVoltage, m_ecgPaintWidget, &EcgPaintWidget::onSetMaxVoltage);
        connect(m_paramWidget, &ParamWidget::ecgTimePerGrid, m_ecgPaintWidget, &EcgPaintWidget::onSetTimeMsPerGridX);
    }

    m_paramWidget->exec();
}

void MainWidget::onSetPortName()
{
    m_ecgDriver->setPortName(m_comBox->currentText());
}

void MainWidget::onUpdatePauseButtonStatus()
{
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if ("暂停" == button->objectName())
    {
        m_pauseButton->setText("继续");
        m_pauseButton->setObjectName("继续");
        emit setPauseStatus(false);
    }
    else
    {
        m_pauseButton->setText("暂停");
        m_pauseButton->setObjectName("暂停");
        emit setPauseStatus(true);
    }
}

void MainWidget::onUpdateReceiveBytes(int bytes)
{
    m_receiveBytes += bytes;
    m_receiveByteNumber->setText("     串口字节数：" + QString::number(m_receiveBytes));
}

void MainWidget::onUpdateDrawnBytes(int bytes)
{
    m_drawnBytes = bytes;
    m_DrawnByteNumber->setText("     显示字节数：" + QString::number(m_drawnBytes));
}

void MainWidget::onResetBytes()
{
    m_receiveBytes = m_drawnBytes = 0;
}