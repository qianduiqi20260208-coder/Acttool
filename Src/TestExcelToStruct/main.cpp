#include <QApplication>
#include "ExcelToStruct.h"
#include <QDebug>
#include "TestWidget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    TestWidget tw;

    QWidget* w = getWidget(); // 获取配置窗体
    tw.addWidget(w);

    tw.setMinimumWidth(1000);
    tw.show();
	
    return a.exec();
}
