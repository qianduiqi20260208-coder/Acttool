#include <QtWidgets/QApplication>
#include <QDebug>
#include "CodeGen.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
	process_excel("ecs_model.h");

	//process_excel("demo.xlsx");
    return 0;
}