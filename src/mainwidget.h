#pragma once

#include <QtWidgets/QWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSlider>
#include <QDialog>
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
    void onVerifyEcgStatus(bool);

signals:
    void startCaptureEcg();
    void stopCaptureEcg();
    void openSerialPort(const QString&);
    void startSegment(const QString&);
    void stopSegment(const QString&);

private slots:
    void onConnectBtnClicked();
    void onOpenParamWidget();
    void onCaptureBtnChanged();
    void onStartVerifyEcg();
    void execMsgDialog(const QString& text);
    void onSerialPortChanged();
    void onSegmentBtnChanged();

private:
    void disableAllButton();
    void onDisconnectBtnChanged();

    const int m_defaultTimerInterval = 3000;
    QDialog* m_messageDlg;
    QString m_messageText;
    DeviceDriver* m_ecgDriver;
    QPushButton* m_startCaptureEcg;
    QPushButton* m_verifyButton;
    QPushButton* m_connectButton;
    QPushButton* m_disconnectButton;
    QPushButton* m_configParamButton;
    QPushButton* m_startSegmentButton;
    QComboBox* m_comBox;
    EcgPaintWidget* m_ecgPaintWidget;
    ParamWidget* m_paramWidget;
    QLabel* m_receiveNumberLabel;
    int m_receiveNumber;
    bool m_deviceReplied;
};
