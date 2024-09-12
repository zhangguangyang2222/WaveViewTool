#include "mainwidget.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QDebug>
#include <QHBoxLayout>

MainWidget::MainWidget(QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    m_ecgPaintWidget = new EcgPaintWidget(this);
    m_ecgPaintWidget->show();
    m_paramWidget = NULL;
    //setStyleSheet("background-color: black");
    /*********************************************************************************/
    this->setWindowTitle("实时心电数据");
    qDebug("mainthread, current thread: %p", QThread::currentThread());

    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    this->resize(screenGeometry.width() * 0.98, screenGeometry.height() * 0.86);
    this->move((screenGeometry.width() - this->width()) / 2, (screenGeometry.height() - this->height()) / 2 - 20);

    QHBoxLayout* hLayout = new QHBoxLayout();
    // 创建串口配置选项
    comBox = new QComboBox(this);
    comBox->setFixedSize(70, 20);
    comBox->setStyleSheet("background-color: gray");
    foreach(const QSerialPortInfo & info, QSerialPortInfo::availablePorts())
    {
        comBox->addItem(info.portName());
    }

    // 创建连接/停止按钮
    connectButton = new QPushButton("连接", this);
    disconnectButton = new QPushButton("断开", this);
    m_startReceive = new QPushButton("开始接收"); 
    configParamButton = new QPushButton("参数配置");

    setStyleSheet("QPushButton{width: 40px; height: 26px}");

    hLayout->addStretch();
    hLayout->addWidget(comBox);
    hLayout->addWidget(connectButton);
    hLayout->addWidget(m_startReceive);
    hLayout->addWidget(disconnectButton);
    hLayout->addWidget(configParamButton);
    hLayout->addStretch();

    m_ecgDriver = new DeviceDriver();
    QVBoxLayout* vlayout = new QVBoxLayout();
    m_ecgPaintWidget->setMinimumHeight(800);
    vlayout->addWidget(m_ecgPaintWidget);
    vlayout->addSpacing(20);

    vlayout->addLayout(hLayout);
    vlayout->addSpacing(20);
    this->setLayout(vlayout);

    connect(connectButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::openSerialPort);
    connect(connectButton, &QPushButton::clicked, this, &MainWidget::onSetPortName);
    connect(disconnectButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::closeSerialPort);
    connect(m_startReceive, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::onStartReceive);

    connect(m_ecgDriver, &DeviceDriver::haveEcgDataInSerialPort, m_ecgPaintWidget, &EcgPaintWidget::onProcessEcgData);
    connect(m_ecgDriver, &DeviceDriver::ecgStopGenerate, m_ecgPaintWidget, &EcgPaintWidget::onStopReceiveEcg);

    connect(configParamButton, &QPushButton::clicked, this, &MainWidget::onOpenParamWidget);
    connect(m_startReceive, &QPushButton::clicked, m_ecgPaintWidget, &EcgPaintWidget::onResetReceive);

    this->setStyleSheet("background-color: white");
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
    m_ecgDriver->setPortName(comBox->currentText());
}
