#include <QDesktopWidget>
#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTimer>
#include <QDateTime>
#include "mainwidget.h"

MainWidget::MainWidget(QWidget* parent)
    : QWidget(parent)
{
    m_paramWidget = NULL;
    m_receiveNumber = 0;
    m_messageDlg = NULL;
    m_deviceReplied = false;
    m_ecgDriver = new DeviceDriver();

    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    this->resize(QApplication::desktop()->screenGeometry().width() * WINDOW_SCALE_TO_SCREEN, screenGeometry.height() * 0.8);
    this->move((screenGeometry.width() - this->width()) / 2, (screenGeometry.height() - this->height()) / 2 - 80);

    setFixedWidth(QApplication::desktop()->screenGeometry().width() * WINDOW_SCALE_TO_SCREEN);

    m_ecgPaintWidget = new EcgPaintWidget();

    m_comBox = new QComboBox(this);
    m_comBox->setFixedSize(70, 20);
    m_comBox->setStyleSheet("background-color: gray");
    foreach(const QSerialPortInfo & info, QSerialPortInfo::availablePorts())
    {
        m_comBox->addItem(info.portName());
    }
    m_comBox->setCurrentIndex(m_comBox->count() - 1);
    m_comBox->setCurrentText(ParamWidget::getEcgParam().ecg_device_port_name);

    m_connectButton = new QPushButton("连接");
    m_verifyButton = new QPushButton("校验");
    m_disconnectButton = new QPushButton("断开");
    m_startCaptureEcg = new QPushButton("开始采集");
    m_configParamButton = new QPushButton("参数配置");
    m_startSegmentButton = new QPushButton("开始截取");

    m_startCaptureEcg->setObjectName("开始采集");
    m_startSegmentButton->setObjectName("开始截取");
    disableAllButton();
    m_connectButton->setEnabled(true);
    m_startSegmentButton->setEnabled(true);

    QVBoxLayout* labelLayout = new QVBoxLayout();
    m_receiveNumberLabel = new QLabel();
    labelLayout->addWidget(m_receiveNumberLabel);

    QHBoxLayout* hLayout = new QHBoxLayout();
    hLayout->addStretch();
    hLayout->addWidget(m_comBox);
    hLayout->addWidget(m_connectButton);
    hLayout->addWidget(m_verifyButton);
    hLayout->addWidget(m_startCaptureEcg);
    hLayout->addWidget(m_disconnectButton);
    hLayout->addWidget(m_configParamButton);
    hLayout->addWidget(m_startSegmentButton);
    hLayout->addStretch();

    QHBoxLayout* ecgLayout = new QHBoxLayout();
    m_ecgPaintWidget->setFixedHeight(ECG_PAINT_RECT_HEIGHT);
    ecgLayout->addWidget(m_ecgPaintWidget, 1000);

    QVBoxLayout* vlayout = new QVBoxLayout();
    vlayout->setContentsMargins(0, 0, 0, 0);
    vlayout->setSpacing(0);

    vlayout->addLayout(ecgLayout);
    vlayout->addSpacing(20);
    vlayout->addLayout(labelLayout);
    vlayout->addSpacing(10);
    vlayout->addLayout(hLayout);
    vlayout->addSpacing(20);
    this->setLayout(vlayout);

    connect(m_connectButton, &QPushButton::clicked, this, &MainWidget::onConnectBtnClicked);
    connect(m_verifyButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::onVerifyEcg);
    connect(m_verifyButton, &QPushButton::clicked, m_ecgPaintWidget, &EcgPaintWidget::onResetPaint);
    connect(m_verifyButton, &QPushButton::clicked, this, &MainWidget::onStartVerifyEcg);
    connect(m_disconnectButton, &QPushButton::clicked, m_ecgDriver, &DeviceDriver::onCloseSerialPort);
    connect(m_disconnectButton, &QPushButton::clicked, this, &MainWidget::onDisconnectBtnChanged);
    connect(this, &MainWidget::stopCaptureEcg, m_ecgPaintWidget, &EcgPaintWidget::onPauseDrawn);
    connect(this, &MainWidget::startCaptureEcg, m_ecgPaintWidget, &EcgPaintWidget::onStartDrawn);
    connect(this, &MainWidget::openSerialPort, m_ecgDriver, &DeviceDriver::onOpenSerialPort);
    
    connect(m_configParamButton, &QPushButton::clicked, this, &MainWidget::onOpenParamWidget);

    connect(this, &MainWidget::startCaptureEcg, m_ecgDriver, &DeviceDriver::onStartReceive);
    connect(this, &MainWidget::stopCaptureEcg, m_ecgDriver, &DeviceDriver::onStopReceive);
    connect(this, &MainWidget::startCaptureEcg, m_ecgPaintWidget, &EcgPaintWidget::onResetPaint);
    connect(m_startCaptureEcg, &QPushButton::clicked, this, &MainWidget::onCaptureBtnChanged);

    connect(m_startSegmentButton, &QPushButton::clicked, this, &MainWidget::onSegmentBtnChanged);
    connect(this, &MainWidget::startSegment, m_ecgPaintWidget, &EcgPaintWidget::onStartSegment);
    connect(this, &MainWidget::stopSegment, m_ecgPaintWidget, &EcgPaintWidget::onStopSegment);

    connect(m_ecgDriver, &DeviceDriver::haveEcgDataToRead, m_ecgPaintWidget, &EcgPaintWidget::onProcessEcgData);
    connect(m_ecgDriver, &DeviceDriver::updateBytes, this, &MainWidget::onUpdateReceiveNumber);
    connect(m_ecgDriver, &DeviceDriver::updateBytes, m_ecgPaintWidget, &EcgPaintWidget::onUpdateDrawnBytes);
    connect(m_ecgDriver, &DeviceDriver::verifyEcgStatus, this, &MainWidget::onVerifyEcgStatus);
    connect(m_ecgDriver, &DeviceDriver::serialPortChanged, this, &MainWidget::onSerialPortChanged);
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
    if ("停止采集" == m_startCaptureEcg->text())
    {
        qCritical() << "Please Stop Capture Ecg!";
        return;
    }
    if (NULL == m_paramWidget)
    {
        m_paramWidget = new ParamWidget();
        connect(m_paramWidget, &ParamWidget::saveSwitchChanged, m_ecgDriver, &DeviceDriver::onSetSaveStatus);
        connect(m_paramWidget, &ParamWidget::setEcgDeviceParam, m_ecgDriver, &DeviceDriver::onSetEcgParam);
        connect(m_paramWidget, &ParamWidget::voltageRangeChanged, m_ecgPaintWidget, &EcgPaintWidget::onVoltageRangeChanged);
        connect(m_paramWidget, &ParamWidget::sampleRateChanged, m_ecgPaintWidget, &EcgPaintWidget::onSampleRateChanged);
        connect(m_paramWidget, &ParamWidget::flowSpeedChanged, m_ecgPaintWidget, &EcgPaintWidget::onFlowSpeedChanged);
        connect(m_paramWidget, &ParamWidget::finished, [this]() {m_paramWidget = NULL; });
        connect(m_paramWidget, &ParamWidget::ecgVoltagePerGrid, m_ecgPaintWidget, &EcgPaintWidget::onSetVoltageMvPerGridY);
        connect(m_paramWidget, &ParamWidget::ecgMinVoltage, m_ecgPaintWidget, &EcgPaintWidget::onSetMinVoltage);
        connect(m_paramWidget, &ParamWidget::ecgMaxVoltage, m_ecgPaintWidget, &EcgPaintWidget::onSetMaxVoltage);
        connect(m_paramWidget, &ParamWidget::ecgTimePerGrid, m_ecgPaintWidget, &EcgPaintWidget::onSetTimeMsPerGridX);
        connect(m_paramWidget, &ParamWidget::setEcgDeviceParam, m_ecgPaintWidget, &EcgPaintWidget::onSetEcgAmpParam);
    }

    m_paramWidget->exec();
}

void MainWidget::onConnectBtnClicked()
{
    disableAllButton();
    m_verifyButton->setEnabled(true);
    m_configParamButton->setEnabled(true);
    m_disconnectButton->setEnabled(true);
    QTimer::singleShot(200, [this]() {
        emit openSerialPort(m_comBox->currentText());
        });
}

void MainWidget::disableAllButton()
{
    m_connectButton->setEnabled(false);
    m_verifyButton->setEnabled(false);
    m_configParamButton->setEnabled(false);
    m_startCaptureEcg->setEnabled(false);
    m_disconnectButton->setEnabled(false);
    m_startSegmentButton->setEnabled(false);
}

void MainWidget::onUpdateReceiveNumber(int num)
{
    m_receiveNumber += num;
    m_receiveNumberLabel->setText("     接收数量：" + QString::number(m_receiveNumber));
    m_deviceReplied = true;
}

void MainWidget::onSegmentBtnChanged()
{
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if ("开始截取" == button->objectName())
    {
        m_startSegmentButton->setText("停止截取");
        m_startSegmentButton->setObjectName("停止截取");
        m_startSegmentButton->setEnabled(true);
        QString startTimeString = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
        emit startSegment(startTimeString);
    }
    else
    {
        m_startSegmentButton->setText("开始截取");
        m_startSegmentButton->setObjectName("开始截取");
        m_startSegmentButton->setEnabled(true);
        QString endTimeString = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
        emit stopSegment(endTimeString);
    }
}

void MainWidget::onCaptureBtnChanged()
{
    disableAllButton();
    m_receiveNumber = 0;
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if ("开始采集" == button->objectName())
    {
        m_startCaptureEcg->setText("停止采集");
        m_startCaptureEcg->setObjectName("停止采集");
        m_startCaptureEcg->setEnabled(true);
        m_startSegmentButton->setEnabled(true);
        m_deviceReplied = false;
        emit startCaptureEcg();
    }
    else
    {
        m_startCaptureEcg->setText("开始采集");
        m_startCaptureEcg->setObjectName("开始采集");
        m_verifyButton->setEnabled(true);
        m_configParamButton->setEnabled(true);
        m_startCaptureEcg->setEnabled(true);
        m_disconnectButton->setEnabled(true);
        emit stopCaptureEcg();
    }
}

void MainWidget::onVerifyEcgStatus(bool on)
{
    if (on)
    {
        //校准成功
        m_startCaptureEcg->setEnabled(true);
        m_messageText = "校准成功";
    }
    else
    {
        m_messageText = "校准失败";
    }

    execMsgDialog(m_messageText);

    m_deviceReplied = true;
    m_verifyButton->setEnabled(true);
    m_configParamButton->setEnabled(true);
    m_startCaptureEcg->setEnabled(true);
    m_disconnectButton->setEnabled(true);
}

void MainWidget::onStartVerifyEcg()
{
    m_deviceReplied = false;
    disableAllButton();
    QTimer::singleShot(m_defaultTimerInterval, [this]() {
        if (!m_deviceReplied)
        {
            m_messageText = "请求超时";
            execMsgDialog(m_messageText);
            onConnectBtnClicked();
        }
    });
}

void MainWidget::onDisconnectBtnChanged()
{
    disableAllButton();
    m_connectButton->setEnabled(true);
}

void MainWidget::execMsgDialog(const QString& text)
{
    //m_messageText = "请求超时";
    if (!m_messageDlg)
    {
        m_messageDlg = new QDialog();
        m_messageDlg->setAttribute(Qt::WA_DeleteOnClose);
        QVBoxLayout* layout = new QVBoxLayout;
        layout->addWidget(new QLabel(text), Qt::AlignCenter);
        m_messageDlg->setLayout(layout);
    }

    m_messageDlg->exec();
    m_messageText = "";
    m_messageDlg = NULL;
}

void MainWidget::onSerialPortChanged()
{
    m_comBox->clear();
    foreach(const QSerialPortInfo & info, QSerialPortInfo::availablePorts())
    {
        m_comBox->addItem(info.portName());
    }
}