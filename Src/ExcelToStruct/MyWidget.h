#pragma once

#include <QWidget>
#include "ui_MyWidget.h"
#include <qvector.h>
#include <qstring.h>

class MyWidget : public QWidget
{
	Q_OBJECT

public:
	MyWidget(QWidget *parent = nullptr);
	static MyWidget* getInstance();
	~MyWidget();
	int getStruct(QString& str);
public slots:
	void button_click();
private:
	void parseStructs(const QString& filepath,
		QVector<QVector<QString>>& inputCellValues,
		QVector<QVector<QString>>& outputCellValues);

	Ui::MyWidgetClass ui;
};