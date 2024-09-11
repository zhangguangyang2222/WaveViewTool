#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QDialog>
#include <QPushButton>

#define INI_CONFIG_FILENAME "./resource/config/clientcpp.ini"
struct EcgParam
{
    int ecg_flow_speed;
    int voltage_range;
    int save_switch;
    int view_span_number;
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

    QSlider* m_ecgFlowSpeed;
    QSlider* m_voltageRange;
    QSlider* m_saveSwitch;
    QSlider* m_viewSpanNumber;

    QPushButton* m_saveParamButton;
    static EcgParam s_ecgParam;
};