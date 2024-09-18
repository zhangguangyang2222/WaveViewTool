#include "mainwidget.h"
#include <QtWidgets/QApplication>
#include "devicedriver.h"

Q_DECLARE_METATYPE(QVector<short>)

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("单道仪心电图示工具V1.3");
    QApplication::setWindowIcon(QIcon(":/DemoForSingleLeadEcgView/resource/ecg.jpg"));
    qRegisterMetaType<QVector<short>>("QVector<short>");
    MainWidget mainWidget;
    mainWidget.setStyleSheet(
            "QWidget {"
            "    background-color: rgb(220, 220, 220);"
            "}"
            "QPushButton {"
            "    width: 75px;"
            "    height: 24px;"
            "}"
            "QPushButton:enabled:hover {"
            "    background: rgb(150, 150, 150);"
            "}"
            "QPushButton:enabled:pressed {"
            "    background: rgb(80, 80, 80);"
            "}"
    );
    mainWidget.show();
    return a.exec();
}
