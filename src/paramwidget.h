#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QDialog>
#include <QPushButton>
#include <QComboBox>

#define INI_CONFIG_FILENAME "./resource/config/clientcpp.ini"
struct EcgParam
{
    int ecg_flow_speed;
    int voltage_range;
    int save_switch;
    int view_span_number;
    int ecg_sample_level;
    int ecg_device_timer_interval;
    int ecg_amp_param;
};

class ParamWidget : public QDialog
{
    Q_OBJECT
public:
    ParamWidget(QWidget* parent = NULL);
    static EcgParam& getEcgParam();

signals:
    void saveSwitchChanged(int);
    void voltageRangeChanged(int);
    void viewSpanNumberChanged(int);
    void flowSpeedChanged(int);
    void startEcgCapture(int level);

private slots:
    void onSetFlowSpeed(int);
    void onSetViewSpanNumber(int);
    void onSetVoltageRange(int);
    void onWriteParamToFile();
    void onSetSaveStatus(int);

private:
    QLabel* m_ecgFlowSpeedLabel;
    QLabel* m_voltageRangeLabel;
    QLabel* m_saveSwitchLabel;
    QLabel* m_viewSpanNumberLabel;
    QLabel* m_ecgSampleLevelLabel;
    QLabel* m_ecgDeviceTimerIntervalLabel;
    QLabel* m_ecgAmpParamLabel;

    QSlider* m_ecgFlowSpeed;
    QSlider* m_voltageRange;
    QSlider* m_saveSwitch;
    QSlider* m_viewSpanNumber;
    QComboBox* m_ecgSampleLevelComboBox;
    QComboBox* m_ecgDeviceTimerIntervalComboBox;
    QComboBox* m_ecgAmpParamComboBox;

    QPushButton* m_saveParamButton;
    static EcgParam s_ecgParam;
};