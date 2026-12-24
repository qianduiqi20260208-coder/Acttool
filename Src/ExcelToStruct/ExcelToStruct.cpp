#include "ExcelToStruct.h"
#include "MyWidget.h"

QWidget* getWidget()
{
	return MyWidget::getInstance();
}

int getStruct(QString& str)
{
	return MyWidget::getInstance()->getStruct(str);
}
