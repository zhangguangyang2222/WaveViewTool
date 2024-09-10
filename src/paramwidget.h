#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QDialog>
#include <QPushButton>

class ParamWidget : public QDialog
{
    Q_OBJECT
public:
    ParamWidget(QWidget* parent = NULL);

signals:
    void saveSwitchChanged(int);
    void voltageRangeChanged(int);
    void viewSpanNumberChanged(int);
    void flowSpeedChanged(int);

private slots:
    void onSetFlowSpeed(int);
    void onSetViewSpanNumber(int);
    void onSetVoltageRange(int);
    void onSetSaveStatus(int);
    void onWriteParamToFile();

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
};