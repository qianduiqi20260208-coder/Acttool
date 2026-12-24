#include "TestWidget.h"
#include "ExcelToStruct.h"
#include <QDebug>
TestWidget::TestWidget(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    connect(ui.pushButton, SIGNAL(clicked()), this, SLOT(fun()));
    ui.plainTextEdit->setReadOnly(true);
}

TestWidget::~TestWidget()
{}
void TestWidget::addWidget(QWidget * widget)
{
    ui.horizontalLayout->addWidget(widget);
}
void TestWidget::fun()
{
    QString str;
    int res = getStruct(str);
    qDebug() << "status:" << res;
    qDebug() << "str:" << str;
    ui.plainTextEdit->clear();
    ui.plainTextEdit->appendPlainText(str);
}