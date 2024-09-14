#pragma once

#include <QtWidgets/QWidget>
#include <QStringList>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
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
    void onUpdateReceiveBytes(int);
    void onUpdateDrawnBytes(int);

signals:
    void setPauseStatus(bool);

private slots:
    void onSetPortName();
    void onOpenParamWidget();
    void onUpdatePauseButtonStatus();
    void onResetBytes();
     
private:
    DeviceDriver* m_ecgDriver;
    QPushButton* m_startReceive;
    QPushButton* m_connectButton;
    QPushButton* m_pauseButton;
    QPushButton* disconnectButton;
    QPushButton* m_configParamButton;
    QComboBox* m_comBox;
    EcgPaintWidget* m_ecgPaintWidget;
    ParamWidget* m_paramWidget;
    QLabel* m_receiveByteNumber;
    QLabel* m_DrawnByteNumber;
    int m_receiveBytes;
    int m_drawnBytes;
};
