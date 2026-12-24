#include "MyWidget.h"

#include <QPlainTextEdit>
#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxchartsheet.h"
#include "xlsxdocument.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"
#include<QFiledialog>
#include<QMessagebox>
#include<QDebug>
#include <QRegularExpression>


using namespace QXlsx;

QString inferDimFromComments(const QStringList& commentLines)
{
	// 支持：
	// // [0] : xxx
	// // [2] : yyy
	// 和：
	// // [0][1] : xxx
	// // [2][3] : yyy
	int maxI = -1;
	int maxJ = -1;
	bool hasSecondIndex = false;

	// 匹配 [0] 或 [0][1]
	QRegularExpression re(R"(\[(\d+)\](?:\[(\d+)\])?)");

	for (const QString& c : commentLines) {
		auto m = re.match(c);
		if (!m.hasMatch())
			continue;

		int i = m.captured(1).toInt();
		if (i > maxI) maxI = i;

		if (m.captured(2).length() > 0) {
			hasSecondIndex = true;
			int j = m.captured(2).toInt();
			if (j > maxJ) maxJ = j;
		}
	}

	// 没解析出东西，就当标量
	if (maxI < 0) {
		return "1";
	}

	// 二维
	if (hasSecondIndex) {
		int rows = maxI + 1;
		int cols = maxJ + 1;
		return QString("[%1][%2]").arg(rows).arg(cols);
	}

	// 一维
	int n = maxI + 1;
	return QString("[%1]").arg(n);
}

MyWidget::MyWidget(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    connect(ui.button_inputexcel, SIGNAL(clicked()), this, SLOT(button_click()));
    ui.label_path->setReadOnly(true);
}

MyWidget* MyWidget::getInstance()
{
    static MyWidget* mw = new MyWidget;
    return mw;
    // TODO: 在此处插入 return 语句
}

MyWidget::~MyWidget()
{}

int input_name_index = -1, input_type_index = -1, input_size_index = -1;

int output_name_index = -1, output_type_index = -1, output_size_index = -1;

int MyWidget::getStruct(QString& str)
{

    QString file_path = ui.label_path->text();

    if (file_path == "")
    {
        return 0;
    }

    QPlainTextEdit* plainTextEdit = new QPlainTextEdit;
    plainTextEdit->setFixedHeight(600);
    plainTextEdit->setFixedWidth(400);
    plainTextEdit->setReadOnly(true);

	


    // 存储单元格数据
    QVector<QVector<QString>> inputCellValues;
	QVector<QVector<QString>> outputCellValues;

	QFileInfo info(file_path);
	QString suffix = info.suffix();   // 例如 "h" / "xlsx"
	if (suffix == "h")
	{
		parseStructs(file_path, inputCellValues, outputCellValues);
	}
	else if(suffix == "xlsx"){

		Document xlsxDoc(file_path);
		if (!xlsxDoc.isLoadPackage()) {
			QMessageBox::information(nullptr, "", "Failed to load Excel file");
			return 1;
		}

		// 读取 'Inputs' 工作表
		Worksheet *sheet1 = static_cast<Worksheet *>(xlsxDoc.sheet("Inputs"));
		if (sheet1 == nullptr) {
			QMessageBox::information(nullptr, "", "'Inputs' sheet not found!");
			
			return 2;
		}

		int maxRow, maxCol;
		QVector<CellLocation> cellLocations = sheet1->getFullCells(&maxRow, &maxCol);

		// 存储单元格数据
		inputCellValues.resize(maxRow);
		for (int i = 0; i < maxRow; ++i) {
			inputCellValues[i].resize(maxCol);
		}

		for (const auto &cl : cellLocations) {
			int row = cl.row - 1;
			int col = cl.col - 1;
			inputCellValues[row][col] = cl.cell->value().toString();
		}

		//获取Name、Variable Type、Variable Dimensions列的下标
		for (int i = 0; i < inputCellValues[0].size(); i++)
		{
			if (inputCellValues[0][i] == "Name")
				input_name_index = i;
			else if (inputCellValues[0][i] == "Variable Type")
				input_type_index = i;
			else if (inputCellValues[0][i] == "Variable Dimensions")
				input_size_index = i;
		}

		if (!inputCellValues.isEmpty()) {
			inputCellValues.remove(0);
		}

		if (input_name_index == -1 || input_type_index == -1 || input_size_index == -1)
		{
			QMessageBox::information(nullptr, "", "column Name or Variable Type or Variable Dimensions not found(Inputs sheet)");
			return 5;
		}

		// 读取 'Outputs' 工作表
		sheet1 = static_cast<Worksheet *>(xlsxDoc.sheet("Outputs"));
		if (sheet1 == nullptr) {
			QMessageBox::information(nullptr, "", "'Outputs' sheet not found!");
			return 4;
		}

		QVector<CellLocation> outputCellLocations = sheet1->getFullCells(&maxRow, &maxCol);

		outputCellValues.resize(maxRow);
		for (int i = 0; i < maxRow; ++i) {
			outputCellValues[i].resize(maxCol);
		}

		for (const auto &cl : outputCellLocations) {
			int row = cl.row - 1;
			int col = cl.col - 1;
			outputCellValues[row][col] = cl.cell->value().toString();
		}

		for (int i = 0; i < outputCellValues[0].size(); i++)
		{
			if (outputCellValues[0][i] == "Name")
				output_name_index = i;
			else if (outputCellValues[0][i] == "Variable Type")
				output_type_index = i;
			else if (outputCellValues[0][i] == "Variable Dimensions")
				output_size_index = i;
		}

		if (!outputCellValues.isEmpty()) {
			outputCellValues.remove(0);
		}

		if (output_name_index == -1 || output_type_index == -1 || output_size_index == -1)
		{
			QMessageBox::information(nullptr, "", "column Name or Variable Type or Variable Dimensions not found((Outputs sheet))");
			return 5;
		}
	}


    if (!ui.radio_input->isChecked() && !ui.radio_output->isChecked() && !ui.radio_all->isChecked())
    {
		QMessageBox::information(nullptr, "", "not select input or output or all");
        return 0;
    }

    //判断是否需要生成input struct
    if (ui.radio_input->isChecked() || ui.radio_all->isChecked())
    {
        plainTextEdit->appendPlainText("struct Inputs\n{\n");
        for (int i = 0; i < inputCellValues.size(); ++i) { 
            QString name = inputCellValues[i][input_name_index];
            QString type = inputCellValues[i][input_type_index];
            QString size = inputCellValues[i][input_size_index];


            if (size == "")
            {
				type = type.remove("*");
                size = "1";
                // 处理第三列数据，根据大小进行不同的处理
                int size_int = size.toInt();
                plainTextEdit->appendPlainText(QString("\t%1 %2;\n").arg(type).arg(name));
            }
            else {
                QVector<QString> tmp;
                QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
                QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项

                // 遍历并输出所有匹配的数字
                while (j.hasNext()) {
                    QRegularExpressionMatch match = j.next();
                    tmp.push_back(match.captured(0));  // 获取匹配到的数字
                }
                if (tmp.size() == 1)
                {

					if (type.contains("*"))
					{
						type = type.remove("*");
						plainTextEdit->appendPlainText(QString("\t%1 %2[%d]; /*The current array is one-dimensional. Please change %d to the actual array dimension.Then delete the comment.*/\n").arg(type).arg(name));
					}
					else {
						type = type.remove("*");
						int size_int = tmp[0].toInt();
						if (size_int > 1) {
							plainTextEdit->appendPlainText(QString("\t%1 %2[%3];\n").arg(type).arg(name).arg(size_int));
						}
						else if (size_int == 1) {
							plainTextEdit->appendPlainText(QString("\t%1 %2;\n").arg(type).arg(name));
						}
					}

                }
                else if (tmp.size() == 2)
                {
					if (type.contains("*"))
					{
						type = type.remove("*");
						plainTextEdit->appendPlainText(QString("\t%1 %2[ %d*%d ];/*The current array is two-dimensional. Please flatten the array and change %d to the actual array dimension (e.g., change variable[2][3] to variable[6]).Then delete the comment.*/\n").arg(type).arg(name));
					}
					else {
						type = type.remove("*");
						int size_int = tmp[0].toInt()*tmp[1].toInt();
						plainTextEdit->appendPlainText(QString("\t%1 %2[%3];\n").arg(type).arg(name).arg(size_int));
					}

                }
            }
        }

        plainTextEdit->appendPlainText("};\n");
    }

    //判断是否需要生成output struct
    if (ui.radio_output->isChecked() || ui.radio_all->isChecked())
    {
        plainTextEdit->appendPlainText("struct Outputs\n{\n");
        for (int i = 0; i < outputCellValues.size(); ++i) { //从第二行开始
            QString name = outputCellValues[i][output_name_index];
            QString type = outputCellValues[i][output_type_index];
            QString size = outputCellValues[i][output_size_index];



			if (size == "")
			{
				size = "1";
				// 处理第三列数据，根据大小进行不同的处理
				int size_int = size.toInt();
				plainTextEdit->appendPlainText(QString("\t%1 %2;\n").arg(type).arg(name));
			}
			else {
				QVector<QString> tmp;
				QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
				QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项

				// 遍历并输出所有匹配的数字
				while (j.hasNext()) {
					QRegularExpressionMatch match = j.next();
					tmp.push_back(match.captured(0));  // 获取匹配到的数字
				}
				if (tmp.size() == 1)
				{
					if (type.contains("*")) {
						type = type.remove("*");
						plainTextEdit->appendPlainText(QString("\t%1 %2[%d];/*The current array is one-dimensional. Please change %d to the actual array dimension.Then delete the comment.*/\n").arg(type).arg(name));
					}
					else {
						type = type.remove("*");
						int size_int = tmp[0].toInt();
						if (size_int > 1) {
							plainTextEdit->appendPlainText(QString("\t%1 %2[%3];\n").arg(type).arg(name).arg(size_int));
						}
						else if (size_int == 1) {
							plainTextEdit->appendPlainText(QString("\t%1 %2;\n").arg(type).arg(name));
						}
					}

				}
				else if (tmp.size() == 2)
				{
					if (type.contains("*")) {
						type = type.remove("*");
						plainTextEdit->appendPlainText(QString("\t%1 %2[ %d*%d ];/*The current array is two-dimensional. Please flatten the array and change %d to the actual array dimension (e.g., change variable[2][3] to variable[6]).Then delete the comment.*/\n").arg(type).arg(name));
					}
					else {
						type = type.remove("*");
						int size_int = tmp[0].toInt()*tmp[1].toInt();
						plainTextEdit->appendPlainText(QString("\t%1 %2[%3];\n").arg(type).arg(name).arg(size_int));
					}
				}
			}
        }
        plainTextEdit->appendPlainText("};\n");
    }

    str = plainTextEdit->toPlainText();
    delete plainTextEdit;

    return 0;
}

void MyWidget::parseStructs(const QString& filepath,
	QVector<QVector<QString>>& inputCellValues,
	QVector<QVector<QString>>& outputCellValues)
{
	input_name_index = 0, input_type_index = 1, input_size_index = 2;
	output_name_index = 0, output_type_index = 1, output_size_index = 2;

	inputCellValues.clear();
	outputCellValues.clear();

	QFile file(filepath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		qDebug() << "Cannot open:" << filepath;
		return;
	}

	QTextStream in(&file);

	bool insideStruct = false;
	bool isInputStruct = false;
	bool isOutputStruct = false;

	// typedef struct input_ecs_S {
	QRegularExpression structBegin(
		R"(typedef\s+struct\s+(\w+))"
	);
	// } input_ecs_S;
	QRegularExpression structEnd(R"(^\}\s*\w+\s*;)");

	// 带 [] 的静态数组
	QRegularExpression varArray(
		R"(([\w\s\*]+?)\s+(\w+)\s*((?:\[\s*\d+\s*\])+)\s*;)"
	);

	// 普通变量 / 指针变量
	QRegularExpression varNormal(
		R"(([\w\s\*]+?)\s+(\w+)\s*;)"
	);

	// 用来缓存紧挨着的注释行
	QStringList commentLines;

	while (!in.atEnd()) {
		QString raw = in.readLine();
		QString line = raw.trimmed();
		if (line.isEmpty()) {
			// 空行打断注释块
			commentLines.clear();
			continue;
		}

		// 预处理指令（#define、#include 等）不参与注释推断
		if (line.startsWith("#")) {
			commentLines.clear();
			continue;
		}

		// 先处理注释：缓存下来，供下一条变量声明使用
		if (line.startsWith("//")) {
			commentLines.append(line);
			continue;
		}

		// 1. 进入 struct
		auto m = structBegin.match(line);
		if (m.hasMatch()) {
			QString structName = m.captured(1);

			insideStruct = true;
			isInputStruct = structName.startsWith("input") && structName.endsWith("_S");
			isOutputStruct = structName.startsWith("output") && structName.endsWith("_S");

			// 这行不是注释，之前的注释块作废
			commentLines.clear();
			continue;
		}

		// 2. 离开 struct
		if (insideStruct && structEnd.match(line).hasMatch()) {
			insideStruct = false;
			isInputStruct = false;
			isOutputStruct = false;
			commentLines.clear();
			continue;
		}

		if (!insideStruct)
			continue;

		// 只关心 input / output 这两类结构体
		if (!isInputStruct && !isOutputStruct)
			continue;

		QVector<QVector<QString>>* targetTable = nullptr;
		if (isInputStruct)  targetTable = &inputCellValues;
		if (isOutputStruct) targetTable = &outputCellValues;

		// 3. 解析带 [] 的静态数组变量
		auto ma = varArray.match(line);
		if (ma.hasMatch()) {
			QString type = ma.captured(1).trimmed();
			QString name = ma.captured(2).trimmed();
			QString dim = ma.captured(3).trimmed();

			// 排除 struct xxx[] 这种嵌套结构
			if (!type.startsWith("struct")) {
				targetTable->append({ name, type, dim });
			}

			commentLines.clear();
			continue;
		}

		// 4. 解析普通变量 / 指针变量
		auto mn = varNormal.match(line);
		if (mn.hasMatch()) {
			QString type = mn.captured(1).trimmed();
			QString name = mn.captured(2).trimmed();

			if (!type.startsWith("struct")) {
				QString dim = "1";

				// 如果是指针类型，根据上面的注释推断维度
				if (type.contains('*')) {
					dim = inferDimFromComments(commentLines);
				}

				targetTable->append({ name, type, dim });
			}

			commentLines.clear();
			continue;
		}

		// 其它非变量行，注释块失效
		commentLines.clear();
	}
}

void MyWidget::button_click()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Select File");
    ui.label_path->clear();
    ui.label_path->setText(filePath);
}
