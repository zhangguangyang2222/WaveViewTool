#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QTextStream>
#include <QFile>
#include "paramwidget.h"

ParamWidget::ParamWidget(QWidget* parent)
    :QDialog(parent)
{
    setWindowTitle("参数配置界面");
    m_message = NULL;
    EcgParam ecgParam = ParamWidget::getEcgParam();

    setAttribute(Qt::WA_DeleteOnClose);
    setFixedSize(300, 400);
    m_ecgFlowSpeed = new QSlider(Qt::Horizontal);
    m_ecgFlowSpeed->setMaximumWidth(200);
    m_ecgFlowSpeed->setMinimum(1);
    m_ecgFlowSpeed->setMaximum(99);
    m_ecgFlowSpeed->setValue(ecgParam.ecg_flow_speed);

    m_voltageRange = new QSlider(Qt::Horizontal);
    m_voltageRange->setMaximumWidth(200);
    m_voltageRange->setMinimum(1);
    m_voltageRange->setMaximum(10);
    m_voltageRange->setValue(ecgParam.voltage_range);

    m_viewSpanNumber = new QSlider(Qt::Horizontal);
    m_viewSpanNumber->setMaximumWidth(200);
    m_viewSpanNumber->setMinimum(1700);
    m_viewSpanNumber->setMaximum(2000);
    m_viewSpanNumber->setValue(ecgParam.view_span_number);

    m_sampleRate = new QSlider(Qt::Horizontal);
    m_sampleRate->setMaximumWidth(200);
    m_sampleRate->setMinimum(1);
    m_sampleRate->setMaximum(10);
    m_sampleRate->setValue(ecgParam.sample_rate);

    m_saveSwitch = new QSlider(Qt::Horizontal);
    m_saveSwitch->setMaximumWidth(40);
    m_saveSwitch->setMinimum(0);
    m_saveSwitch->setMaximum(1);
    m_saveSwitch->setValue(ecgParam.save_switch);

    m_ecgFlowSpeedLabel = new QLabel(QString::number(ecgParam.ecg_flow_speed));
    m_voltageRangeLabel = new QLabel(QString::number((double)ecgParam.voltage_range * 0.2f, 'f', 1));
    m_saveSwitchLabel = new QLabel(ecgParam.save_switch ? "开" : "关");
    m_viewSpanNumberLabel = new QLabel(QString::number(ecgParam.view_span_number));
    m_sampleRateLabel = new QLabel(QString::number(ecgParam.sample_rate, 'f', 1));

    m_saveParamButton = new QPushButton("保存");
    m_resetParamButton = new QPushButton("重置");

    m_resetParamButton->setAutoDefault(false);
    m_saveParamButton->setAutoDefault(false);
    const int comboxWidth = 60;
    m_ecgSampleLevelLabel = new QLabel();
    m_ecgDeviceTimerIntervalLabel = new QLabel();

    m_ecgSampleLevelComboBox = new QComboBox();
    int i = 0;
    for (i = 0; i < 10; i++)
    {
        m_ecgSampleLevelComboBox->addItem(QString::number(i + 1));
    }
    int ecg_sample_level = ecgParam.ecg_sample_level;
    if (ecg_sample_level > 0 && ecg_sample_level < 11)
    {
        m_ecgSampleLevelComboBox->setCurrentText(QString::number(ecg_sample_level));
    }
    m_ecgSampleLevelComboBox->setFixedWidth(comboxWidth);

    m_ecgAmpParamComboBox = new QComboBox();
    for (i = 1; i <= 8; i++)
    {
        m_ecgAmpParamComboBox->addItem(QString::number(i));
    }
    int ecg_amp_parameter = ecgParam.ecg_amp_param;
    if (ecg_amp_parameter > 0 && ecg_amp_parameter <= 8)
    {
        m_ecgAmpParamComboBox->setCurrentText(QString::number(ecg_amp_parameter));
    }
    m_ecgAmpParamComboBox->setFixedWidth(comboxWidth);

    
    m_ecgVoltagePerGrid = new QComboBox();
    for (i = 1; i < 11; i++)
    {
        m_ecgVoltagePerGrid->addItem(QString::number(i * 0.1f, 'f', 1));
    }
    double ecg_voltage_per_grid = ecgParam.ecg_voltage_per_grid;
    if (ecg_voltage_per_grid >= 0.1f && ecg_voltage_per_grid <= 1.0f)
    {
        m_ecgVoltagePerGrid->setCurrentText(QString::number(ecg_voltage_per_grid, 'f', 1));
    }
    m_ecgVoltagePerGrid->setFixedWidth(comboxWidth);

    m_ecgMinVoltage = new QComboBox();
    for (i = -8; i < 9; i++)
    {
        m_ecgMinVoltage->addItem(QString::number(i * 0.5, 'f', 1));
    }

    double ecg_min_voltage = ecgParam.ecg_min_voltage;

    m_ecgMinVoltage->setCurrentText(QString::number(ecg_min_voltage, 'f', 1));

    m_ecgMinVoltage->setFixedWidth(comboxWidth);

    m_ecgMaxVoltage = new QComboBox();
    for (i = 0; i < 21; i++)
    {
        m_ecgMaxVoltage->addItem(QString::number(i * 0.5, 'f', 1));
    }

    double ecg_max_voltage = ecgParam.ecg_max_voltage;
    if (ecg_max_voltage > 0.4)
    {
        m_ecgMaxVoltage->setCurrentText(QString::number(ecg_max_voltage, 'f', 1));
    }
    m_ecgMaxVoltage->setFixedWidth(comboxWidth);

    m_ecgTimePerGrid = new QComboBox();
    for (i = 1; i < 101; i++)
    {
        m_ecgTimePerGrid->addItem(QString::number(i * 10));
    }
    int ecg_time_per_grid = ecgParam.ecg_time_per_grid;
    if (ecg_time_per_grid > 0)
    {
        m_ecgTimePerGrid->setCurrentText(QString::number(ecg_time_per_grid));
    }
    m_ecgTimePerGrid->setFixedWidth(comboxWidth);

    QHBoxLayout* ecgSampleLeveLayout = new QHBoxLayout();
    ecgSampleLeveLayout->addWidget(new QLabel("电生理采样档位："));
    ecgSampleLeveLayout->addWidget(m_ecgSampleLevelComboBox);

    QHBoxLayout* ecgAmpParamLayout = new QHBoxLayout();
    ecgAmpParamLayout->addWidget(new QLabel("心电信号放大参数："));
    ecgAmpParamLayout->addWidget(m_ecgAmpParamComboBox);

    QHBoxLayout* ecgVoltagePerGridLayout = new QHBoxLayout();
    ecgVoltagePerGridLayout->addWidget(new QLabel("单位电压(mV)："));
    ecgVoltagePerGridLayout->addWidget(m_ecgVoltagePerGrid);

    QHBoxLayout* ecgTimePerGridLayout = new QHBoxLayout();
    ecgTimePerGridLayout->addWidget(new QLabel("单位时间(ms)："));
    ecgTimePerGridLayout->addWidget(m_ecgTimePerGrid);

    QHBoxLayout* ecgMinVoltageLayout = new QHBoxLayout();
    ecgMinVoltageLayout->addWidget(new QLabel("最小电压(mV)："));
    ecgMinVoltageLayout->addWidget(m_ecgMinVoltage);

    QHBoxLayout* ecgMaxVoltageLayout = new QHBoxLayout();
    ecgMaxVoltageLayout->addWidget(new QLabel("最大电压(mV)："));
    ecgMaxVoltageLayout->addWidget(m_ecgMaxVoltage);
    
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
    m_voltageRangeLayout->addWidget(new QLabel("纵轴比例尺：    "));
    m_voltageRangeLayout->addWidget(m_voltageRange);
    m_voltageRangeLayout->addWidget(m_voltageRangeLabel);

    QHBoxLayout* m_sampleRateLayout = new QHBoxLayout();
    m_sampleRateLayout->addWidget(new QLabel("横轴比例尺：    "));
    m_sampleRateLayout->addWidget(m_sampleRate);
    m_sampleRateLayout->addWidget(m_sampleRateLabel);

    QHBoxLayout* m_saveSwitchLayout = new QHBoxLayout();
    m_saveSwitchLayout->addWidget(new QLabel("保存：  "));
    m_saveSwitchLayout->addWidget(m_saveSwitch, Qt::AlignLeft);
    m_saveSwitchLayout->addWidget(m_saveSwitchLabel);

    QHBoxLayout* m_saveParamLayout = new QHBoxLayout();
    m_resetParamButton->setMaximumWidth(100);
    m_saveParamButton->setMaximumWidth(100);
    m_saveParamLayout->addWidget(m_resetParamButton);
    m_saveParamLayout->addWidget(m_saveParamButton);

    vlayout->addLayout(viewSpanNumberLayout);
    vlayout->addLayout(ecgFlowSpeedLayout);
    vlayout->addLayout(m_voltageRangeLayout);
    vlayout->addLayout(m_sampleRateLayout);
    vlayout->addLayout(m_saveSwitchLayout);
    vlayout->addLayout(ecgSampleLeveLayout);
    vlayout->addLayout(ecgAmpParamLayout);
    vlayout->addLayout(ecgVoltagePerGridLayout);
    vlayout->addLayout(ecgTimePerGridLayout);
    vlayout->addLayout(ecgMinVoltageLayout);
    vlayout->addLayout(ecgMaxVoltageLayout);
    vlayout->addSpacing(20);
    vlayout->addLayout(m_saveParamLayout);
    vlayout->addSpacing(10);
    this->setLayout(vlayout);
     
    connect(m_ecgFlowSpeed, &QSlider::valueChanged, this, &ParamWidget::onSetFlowSpeed);
    connect(m_viewSpanNumber, &QSlider::valueChanged, this, &ParamWidget::onSetViewSpanNumber);
    connect(m_sampleRate, &QSlider::valueChanged, this, &ParamWidget::onSetSampleRate);
    connect(m_voltageRange, &QSlider::valueChanged, this, &ParamWidget::onSetVoltageRange);
    connect(m_saveSwitch, &QSlider::valueChanged, this, &ParamWidget::onSetSaveStatus);
    connect(m_saveParamButton, &QPushButton::clicked, this, &ParamWidget::onWriteParamToFile);
    connect(m_resetParamButton, &QPushButton::clicked, this, &ParamWidget::onResetParam);
    connect(m_ecgVoltagePerGrid, &QComboBox::currentTextChanged, this, &ParamWidget::ecgVoltagePerGrid);
    connect(m_ecgMaxVoltage, &QComboBox::currentTextChanged, this, &ParamWidget::onCheckMaxMinVoltage);
    connect(m_ecgMinVoltage, &QComboBox::currentTextChanged, this, &ParamWidget::onCheckMaxMinVoltage);
    connect(m_ecgTimePerGrid, &QComboBox::currentTextChanged, this, &ParamWidget::ecgTimePerGrid);
    
    setStyleSheet("QComboBox{min-width: 80px;}");
}

void ParamWidget::onCheckMaxMinVoltage(const QString& value)
{
    QComboBox* widget = qobject_cast<QComboBox*>(sender());
    float voltage = value.toFloat();
    if (widget == m_ecgMaxVoltage)
    {
        //设置的最大电压
        if (voltage <= m_ecgMinVoltage->currentText().toFloat())
        {
            m_ecgMaxVoltage->setCurrentText(QString::number(ParamWidget::getEcgParam().ecg_max_voltage, 'f', 1));
            m_ecgMinVoltage->setCurrentText(QString::number(ParamWidget::getEcgParam().ecg_min_voltage, 'f', 1));
        }
        else
        {
            emit ecgMaxVoltage(value);
        }
    }
    else
    {
        //设置的最小电压
        if (voltage >= m_ecgMaxVoltage->currentText().toFloat())
        {
            m_ecgMaxVoltage->setCurrentText(QString::number(ParamWidget::getEcgParam().ecg_max_voltage, 'f', 1));
            m_ecgMinVoltage->setCurrentText(QString::number(ParamWidget::getEcgParam().ecg_min_voltage, 'f', 1));
        }
        else
        {
            emit ecgMinVoltage(value);
        }
    }
}

void ParamWidget::onSetEcgDeviceParam()
{
    int ecgMixData = 0;
    ecgMixData |= (m_ecgAmpParamComboBox->currentText().toUShort() << 16);
    ecgMixData |= (m_ecgSampleLevelComboBox->currentText().toUShort());
    emit setEcgDeviceParam(ecgMixData);
}

void ParamWidget::onResetParam()
{
    if (99 != m_ecgFlowSpeed->value())
    {
        m_ecgFlowSpeed->setValue(99);
        onSetFlowSpeed(99);
    }
    
    if (5 != m_voltageRange->value())
    {
        m_voltageRange->setValue(5);
        onSetVoltageRange(5);
    }
    
    if (0 != m_saveSwitch->value())
    {
        m_saveSwitch->setValue(0);
        onSetSaveStatus(0);
    }
    
    if (1800 != m_viewSpanNumber->value())
    {
        m_viewSpanNumber->setValue(1800);
        onSetViewSpanNumber(1800);
    }
    
    if (1 != m_sampleRate->value())
    {
        m_sampleRate->setValue(1);
        onSetSampleRate(1);
    }

    if ("8" != m_ecgSampleLevelComboBox->currentText() || "1" != m_ecgAmpParamComboBox->currentText())
    {
        m_ecgSampleLevelComboBox->setCurrentText("8");
        m_ecgAmpParamComboBox->setCurrentText("1");
        onSetEcgDeviceParam();
    }

    if ("1.0" != m_ecgVoltagePerGrid->currentText())
    {
        m_ecgVoltagePerGrid->setCurrentText("1.0");
        emit ecgVoltagePerGrid(m_ecgVoltagePerGrid->currentText());
    }

    if ("100" != m_ecgTimePerGrid->currentText())
    {
        m_ecgTimePerGrid->setCurrentText("100");
        emit ecgTimePerGrid(m_ecgTimePerGrid->currentText());
    }

    if ("4.0" != m_ecgMaxVoltage->currentText())
    {
        m_ecgMaxVoltage->setCurrentText("4.0");
        emit ecgMaxVoltage(m_ecgMaxVoltage->currentText());
    }

    if ("-2.0" != m_ecgMinVoltage->currentText())
    {
        m_ecgMinVoltage->setCurrentText("-2.0");
        emit ecgMinVoltage(m_ecgMinVoltage->currentText());
    }
}

void ParamWidget::onWriteParamToFile()
{
    QSettings settings(INI_CONFIG_FILENAME, QSettings::IniFormat);
    settings.setValue("EcgParam/ecg_flow_speed", QString::number(m_ecgFlowSpeed->value()));
    settings.setValue("EcgParam/voltage_range", QString::number(m_voltageRange->value()));
    settings.setValue("EcgParam/save_switch", QString::number(m_saveSwitch->value()));
    settings.setValue("EcgParam/view_span_number", QString::number(m_viewSpanNumber->value()));
    settings.setValue("EcgParam/sample_rate", QString::number(m_sampleRate->value()));
    settings.setValue("EcgParam/ecg_sample_level", m_ecgSampleLevelComboBox->currentText());
    settings.setValue("EcgParam/ecg_amp_param", m_ecgAmpParamComboBox->currentText());
    settings.setValue("EcgParam/ecg_voltage_per_grid", m_ecgVoltagePerGrid->currentText());
    settings.setValue("EcgParam/ecg_min_voltage", m_ecgMinVoltage->currentText());
    settings.setValue("EcgParam/ecg_max_voltage", m_ecgMaxVoltage->currentText());
    settings.setValue("EcgParam/ecg_time_per_grid", m_ecgTimePerGrid->currentText());

    onSetEcgDeviceParam();

    if (!m_message)
    {
        m_message = new QDialog(this);
        m_message->setAttribute(Qt::WA_DeleteOnClose);
        m_message->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
        m_message->setMinimumWidth(160);
        m_message->setWindowTitle("消息");
        QVBoxLayout* layout = new QVBoxLayout(m_message);
        layout->addWidget(new QLabel("保存成功"));
    }

    m_message->exec();
    m_message = NULL;
}

void ParamWidget::saveConfig(const QString& key, const QString& value)
{
    static QString configFilePath = "";
    if (configFilePath.isEmpty())
    {
        configFilePath = INI_CONFIG_FILENAME;
    }

    QSettings settings(configFilePath, QSettings::IniFormat);
    settings.setValue(key, value);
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
    m_voltageRangeLabel->setText(QString::number((double)value*0.2f, 'f', 1));
    emit voltageRangeChanged(value);
}

void ParamWidget::onSetSampleRate(int value)
{
    m_sampleRateLabel->setText(QString::number(value, 'f', 1));
    emit sampleRateChanged(value);
}

void ParamWidget::onSetSaveStatus(int value)
{
    QString zhString = value ? "开" : "关";
    m_saveSwitchLabel->setText(zhString);
    emit saveSwitchChanged(value);
}


EcgParam ParamWidget::s_ecgParam;
EcgParam& ParamWidget::getEcgParam()
{
    QSettings settings(INI_CONFIG_FILENAME, QSettings::IniFormat);
    s_ecgParam.ecg_flow_speed = settings.value("EcgParam/ecg_flow_speed").toString().toInt();
    s_ecgParam.voltage_range = settings.value("EcgParam/voltage_range").toString().toInt();
    s_ecgParam.save_switch = settings.value("EcgParam/save_switch").toString().toInt();
    s_ecgParam.view_span_number = settings.value("EcgParam/view_span_number").toString().toInt();
    s_ecgParam.sample_rate = settings.value("EcgParam/sample_rate").toString().toInt();
    s_ecgParam.ecg_sample_level = settings.value("EcgParam/ecg_sample_level").toString().toInt();
    s_ecgParam.ecg_device_timer_interval = settings.value("EcgParam/ecg_device_timer_interval").toString().toInt();
    s_ecgParam.ecg_amp_param = settings.value("EcgParam/ecg_amp_param").toString().toInt();
    s_ecgParam.ecg_voltage_per_grid = settings.value("EcgParam/ecg_voltage_per_grid").toString().toDouble();
    s_ecgParam.ecg_min_voltage = settings.value("EcgParam/ecg_min_voltage").toString().toDouble();
    s_ecgParam.ecg_max_voltage = settings.value("EcgParam/ecg_max_voltage").toString().toDouble();
    s_ecgParam.ecg_time_per_grid = settings.value("EcgParam/ecg_time_per_grid").toString().toInt();
    s_ecgParam.ecg_device_port_name = settings.value("EcgParam/ecg_device_port_name").toString();

    return s_ecgParam;
}

void ParamWidget::writeECGDataToFile(const QString& fileName, const QString& str)
{
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) 
    {
        return;
    }

    QTextStream out(&file);

    out << str << "\n";

    file.close();
}

void ParamWidget::writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData)
{
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::WriteOnly))
    {
        return;
    }

    QTextStream out(&file);

    for (short value : ecgData)
    {
        out << value << "\n";
    }

    file.close();
}

bool ParamWidget::deleteFile(const QString& fileName)
{
    QFile file(fileName);
    return file.remove();
}