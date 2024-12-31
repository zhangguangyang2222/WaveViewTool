#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QDialog>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>

#define INI_CONFIG_FILENAME "./resource/config/clientcpp.ini"
#define VOLTAGE_THRESHOLD 400
#define SMOOTH_ALG
#define ECG_SAMPLE_TOTAL_LEVEL 10
#define ECG_AMP_TOTAL_LEVEL 8

struct EcgParam
{
    int ecg_flow_speed;
    int voltage_range;
    int save_switch;
    int view_span_number;
    int sample_rate;
    int ecg_sample_level;
    int ecg_device_timer_interval;
    int ecg_amp_param;
    double ecg_voltage_per_grid;
    double ecg_min_voltage;
    double ecg_max_voltage;
    int ecg_time_per_grid;
    QString ecg_device_port_name;
};

class ParamWidget : public QDialog
{
    Q_OBJECT
public:
    ParamWidget(QWidget* parent = NULL);
    static EcgParam& getEcgParam();
    static void writeECGDataToFile(const QString& fileName, const QString& str);
    static void writeECGDataToFile(const QString& fileName, const QVector<short>& ecgData);
    static bool deleteFile(const QString& fileName);
    static void saveConfig(const QString& key, const QString& value);

signals:
    void saveSwitchChanged(int);
    void voltageRangeChanged(int);
    void viewSpanNumberChanged(int);
    void flowSpeedChanged(int);
    void sampleRateChanged(int);
    void setEcgDeviceParam(int level);
    void ecgVoltagePerGrid(const QString&);
    void ecgMinVoltage(const QString&);
    void ecgMaxVoltage(const QString&);
    void ecgTimePerGrid(const QString&);
    void ecgAmpParam(const QString&);

private slots:
    void onSetFlowSpeed(int);
    void onSetViewSpanNumber(int);
    void onSetVoltageRange(int);
    void onWriteParamToFile();
    void onSetSaveStatus(int);
    void onSetSampleRate(int);
    void onResetParam();
    void onCheckMaxMinVoltage(const QString& value);
    void onSetEcgDeviceParam();

private:
    QLabel* m_ecgFlowSpeedLabel;
    QLabel* m_voltageRangeLabel;
    QLabel* m_saveSwitchLabel;
    QLabel* m_viewSpanNumberLabel;
    QLabel* m_sampleRateLabel;
    QLabel* m_ecgSampleLevelLabel;
    QLabel* m_ecgDeviceTimerIntervalLabel;
    QLabel* m_ecgAmpParamLabel;

    QSlider* m_ecgFlowSpeed;
    QSlider* m_voltageRange;
    QSlider* m_saveSwitch;
    QSlider* m_viewSpanNumber;
    QSlider* m_sampleRate;
    QComboBox* m_ecgSampleLevelComboBox;
    QComboBox* m_ecgAmpParamComboBox;
    QComboBox* m_ecgVoltagePerGrid;
    QComboBox* m_ecgMinVoltage;
    QComboBox* m_ecgMaxVoltage;
    QComboBox* m_ecgTimePerGrid;

    QPushButton* m_saveParamButton;
    QPushButton* m_resetParamButton;
    QDialog* m_message;
    static EcgParam s_ecgParam;
};