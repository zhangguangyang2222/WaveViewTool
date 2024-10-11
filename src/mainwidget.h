#pragma once

#include <QtWidgets/QWidget>
#include <QStringList>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSlider>
#include "devicedriver.h"
#include "ecgpaintwidget.h"
#include "paramwidget.h"

class MainWidget : public QWidget
{
    Q_OBJECT

public:
    MainWidget(QWidget *parent = nullptr);
    ~MainWidget();

public slots:
    void onUpdateReceiveNumber(int);

signals:
    void setPauseStatus(bool);
    void startCaptureEcg();
    void stopCaptureEcg();

private slots:
    void onSetPortName();
    void onOpenParamWidget();
    void onUpdatePauseButtonStatus();
    void onUpdateButtonStatus();
     
private:
    DeviceDriver* m_ecgDriver;
    QPushButton* m_startCaptureEcg;
    QPushButton* m_verifyButton;
    QPushButton* m_connectButton;
    QPushButton* m_pauseButton;
    QPushButton* m_disconnectButton;
    QPushButton* m_configParamButton;
    QComboBox* m_comBox;
    EcgPaintWidget* m_ecgPaintWidget;
    ParamWidget* m_paramWidget;
    QLabel* m_receiveNumberLabel;
    QSlider* m_baseLineSlider;
    int m_receiveNumber;
};
