#include "paramwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

ParamWidget::ParamWidget(QWidget* parent)
    :QDialog(parent)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setFixedSize(320, 340);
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

    m_viewSpanNumber = new QSlider(Qt::Horizontal);
    m_viewSpanNumber->setMaximumWidth(200);
    m_viewSpanNumber->setMinimum(100);
    m_viewSpanNumber->setMaximum(1800);
    m_viewSpanNumber->setValue(1500);

    m_saveSwitch = new QSlider(Qt::Horizontal);
    m_saveSwitch->setMaximumWidth(40);
    m_saveSwitch->setMinimum(0);
    m_saveSwitch->setMaximum(1);
    m_saveSwitch->setValue(0);

    m_ecgFlowSpeedLabel = new QLabel(QString::number(m_ecgFlowSpeed->value()));
    m_voltageRangeLabel = new QLabel(QString::number(m_voltageRange->value()));
    m_saveSwitchLabel = new QLabel(m_saveSwitch->value() ? "开" : "关");
    m_viewSpanNumberLabel = new QLabel(QString::number(m_viewSpanNumber->value()));

    m_saveParamButton = new QPushButton("保存");

    QVBoxLayout* vlayout = new QVBoxLayout();
    //vlayout->addSpacing(30);
    QHBoxLayout* viewSpanNumberLayout = new QHBoxLayout();
    viewSpanNumberLayout->addWidget(new QLabel("显示数量："));
    viewSpanNumberLayout->addWidget(m_viewSpanNumber);
    viewSpanNumberLayout->addWidget(m_viewSpanNumberLabel);

    QHBoxLayout* ecgFlowSpeedLayout = new QHBoxLayout();
    ecgFlowSpeedLayout->addWidget(new QLabel("流速：    "));
    ecgFlowSpeedLayout->addWidget(m_ecgFlowSpeed);
    ecgFlowSpeedLayout->addWidget(m_ecgFlowSpeedLabel);

    QHBoxLayout* m_voltageRangeLayout = new QHBoxLayout();
    m_voltageRangeLayout->addWidget(new QLabel("幅值：    "));
    m_voltageRangeLayout->addWidget(m_voltageRange);
    m_voltageRangeLayout->addWidget(m_voltageRangeLabel);

    QHBoxLayout* m_saveSwitchLayout = new QHBoxLayout();
    m_saveSwitchLayout->addWidget(new QLabel("保存：  "));
    m_saveSwitchLayout->addWidget(m_saveSwitch, Qt::AlignLeft);
    m_saveSwitchLayout->addWidget(m_saveSwitchLabel);

    QHBoxLayout* m_saveParamLayout = new QHBoxLayout();
    m_saveParamButton->setMaximumWidth(100);
    m_saveParamLayout->addWidget(m_saveParamButton, Qt::AlignCenter);

    vlayout->addLayout(viewSpanNumberLayout);
    vlayout->addLayout(ecgFlowSpeedLayout);
    vlayout->addLayout(m_voltageRangeLayout);
    vlayout->addLayout(m_saveSwitchLayout);
    vlayout->addSpacing(20);
    vlayout->addLayout(m_saveParamLayout);
    vlayout->addSpacing(10);
    this->setLayout(vlayout);

    connect(m_ecgFlowSpeed, &QSlider::valueChanged, this, &ParamWidget::onSetFlowSpeed);
    connect(m_viewSpanNumber, &QSlider::valueChanged, this, &ParamWidget::onSetViewSpanNumber);
    connect(m_voltageRange, &QSlider::valueChanged, this, &ParamWidget::onSetVoltageRange);
    connect(m_saveSwitch, &QSlider::valueChanged, this, &ParamWidget::onSetSaveStatus);
    connect(m_saveParamButton, &QPushButton::clicked, this, &ParamWidget::onWriteParamToFile);
}

void ParamWidget::onWriteParamToFile()
{
    QString configFilePath = "./resources/config/clientcpp.ini";
    //QSettings settings(configFilePath, QSettings::IniFormat);
}

void ParamWidget::onSetFlowSpeed(int value)
{
    m_ecgFlowSpeedLabel->setText(QString::number(value));
    emit flowSpeedChanged(value);
}

void ParamWidget::onSetViewSpanNumber(int value)
{
    m_viewSpanNumberLabel->setText(QString::number(value));
    emit viewSpanNumberChanged(value);
}

void ParamWidget::onSetVoltageRange(int value)
{
    m_voltageRangeLabel->setText(QString::number(value));
    emit voltageRangeChanged(value);
}

void ParamWidget::onSetSaveStatus(int value)
{
    QString zhString = value ? "开" : "关";
    m_saveSwitchLabel->setText(zhString);
    emit saveSwitchChanged(value);
}