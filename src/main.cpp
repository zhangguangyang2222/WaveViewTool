#include "mainwidget.h"
#include <QtWidgets/QApplication>

#include "devicedriver.h"
Q_DECLARE_METATYPE(QVector<short>)


int main(int argc, char* argv[])
{
    QApplication a(argc, argv);

    QApplication::setApplicationName("单道仪心电图示工具V1.1");
    QApplication::setWindowIcon(QIcon(":/DemoForSingleLeadEcgView/resource/ecg.jpg"));

    qRegisterMetaType<QVector<short>>("QVector<short>");

    MainWidget ecgWidget;
    ecgWidget.show();
    return a.exec();
}
