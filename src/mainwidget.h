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

private slots:
    void onSetPortName();
    void onOpenParamWidget();
     
private:
    DeviceDriver* m_ecgDriver;
    QPushButton* m_startReceive;
    QPushButton* connectButton;
    QPushButton* disconnectButton;
    QPushButton* configParamButton;
    QComboBox* comBox;
    EcgPaintWidget* m_ecgPaintWidget;
    ParamWidget* m_paramWidget;
};
