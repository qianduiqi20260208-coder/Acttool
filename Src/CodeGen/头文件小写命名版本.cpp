#include "CodeGen.h"

#include <iostream>
#include <vector>
#include<fstream>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QVariant>
#include <QtCore>
#include <QtGlobal>
#include <QMessageBox>
#include <QFileDialog>
#include <QMap>

using namespace std;

#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxchartsheet.h"
#include "xlsxdocument.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"

using namespace QXlsx;

extern "C" {
	/*
	Description:分别生成开头、中间、结尾三个部分
	Parameter:
	@file 输出文件的指针
	@inputCellValues 保存input表格单元格数据的二维数组
	@outputCellValues 保存output表格单元格数据的二维数组
	@input_index 保存input表中name,type,size字段下标的数组
	@output_index 保存output表中name,type,size字段下标的数组
	*/
	void process_begin_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[]);
	void process_middle_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[]);
	void process_end_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[]);
	//获取数组的大小
	int getSizeInt(QString size)
	{
		int size_int = 1;
		if (size == "")
		{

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
				size_int = tmp[0].toInt();
			}
			else if (tmp.size() == 2)
			{
				size_int = tmp[0].toInt()*tmp[1].toInt();
			}
		}
		return size_int;
	}
	/*
	Description:读取excel中的数据，自动生成代码
	Parameter:
	@excel_file_path 需要读取excel的路径
	*/

	/*
	生成代码示例：
	一：
	#include "Simulation.h"
	ComacDataStructrue_S *comacDataStructure;
	struct L04_IN_AEROCOMAC_Value
	{

	二：
	CSI_Bool Simulation::shutdown()
	{
		free(comacDataStructure->input_aero->L04_I_AEROCOMAC_i2);
		delete comacDataStructure->input_aero;
		delete comacDataStructure->output_aero;
		delete comacDataStructure;
		return TRUE;
	}
	CSI_Bool Simulation::save(CSI_ParticipantHandle aParticipantHandle)
	{
		return TRUE;
	}
	CSI_Bool Simulation::restore(CSI_ParticipantHandle aParticipantHandle)
	{
		return TRUE;
	}
	*/
	CODEGEN_EXPORT void process_excel(QString excel_file_path)
	{
		// 创建一个保存文件的对话框
		QString output_file_path = QFileDialog::getSaveFileName(
			nullptr,                          // 父窗口，nullptr表示没有父窗口
			"select file location",             // 对话框标题
			"",                               // 初始目录，可以为空
			"Output Files (Simulation.cpp)" // 过滤器，指定显示的文件类型
		);

		if (output_file_path == "") {
			QMessageBox::critical(nullptr, "CodeGen", "output_file_path为空");
			return;
		}
		// 打开输出文件进行写操作
		std::ofstream file(output_file_path.toStdString());

		// 生成第一部分代码
		file << "#include \"Simulation.h\"\n#include \"Logger.h\"\n\n#ifdef __linux__\n__attribute__((visibility(\"default\"))) void SACSCEntryPoint(ComacDataStructure_S *ComacDataStructure);\n#endif\n\n"
			"#ifndef __linux__\n#define LOAD_DLL 1\n#include \"LoadLibray.h\"\n#else\n#define LOAD_DLL 0\n#endif\n\n#if LOAD_DLL\nvoid* pDll = nullptr;\n\n"
			"typedef void(*SACSCEntryPointFunc)(ComacDataStructure_S *ComacDataStructure);\nSACSCEntryPointFunc pSACSCEntryPoint = nullptr;\n#endif\n\n";
		file << "ComacDataStructure_S *s_sacsc;\n";
		file << "struct IN_Value\n{\n";

		// 打开 Excel 文件
		Document xlsxDoc(excel_file_path);
		if (!xlsxDoc.isLoadPackage()) {
			//QMessageBox::critical(nullptr, "CodeGen",QString("Failed to load Excel file:%s").arg(excel_file_path));
			qCritical() << "Failed to load Excel file:" << excel_file_path;
			return;
		}

		// 读取 'Inputs' 工作表
		Worksheet *sheet1 = static_cast<Worksheet *>(xlsxDoc.sheet("Inputs"));
		if (sheet1 == nullptr) {
			QMessageBox::critical(nullptr, "CodeGen", "'Inputs' sheet not found!");
			qCritical() << "'Inputs' sheet not found!";
			return;
		}
		// 读取 'Outputs' 工作表
		Worksheet *sheet2 = static_cast<Worksheet *>(xlsxDoc.sheet("Outputs"));
		if (sheet2 == nullptr) {
			QMessageBox::critical(nullptr, "CodeGen", "'Outputs' sheet not found!");
			qCritical() << "'Outputs' sheet not found!";
			return;
		}

		int maxRow, maxCol;
		QVector<CellLocation> cellLocations = sheet1->getFullCells(&maxRow, &maxCol);

		// 存储单元格数据
		QVector<QVector<QString>> inputCellValues(maxRow, QVector<QString>(maxCol));
		for (const auto &cl : cellLocations) {
			int row = cl.row - 1;
			int col = cl.col - 1;
			inputCellValues[row][col] = cl.cell->value().toString();
		}
		//获取Name、Variable Type、Variable Dimensions列的下标
		int input_index[3] = { -1,-1,-1 };//依次是name_index,type_index,size_index
		for (int i = 0; i < inputCellValues[0].size(); i++)
		{
			if (inputCellValues[0][i] == "Name")
				input_index[0] = i;
			else if (inputCellValues[0][i] == "Variable Type")
				input_index[1] = i;
			else if (inputCellValues[0][i] == "Variable Dimensions")
				input_index[2] = i;
		}
		if (input_index[0] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Name not found(input_sheet)");
			qCritical() << "column Name not found(input_sheet)";
			return;
		}

		if (input_index[1] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Variable Type not found(input_sheet)");
			qCritical() << "column Variable Type not found(input_sheet)";
			return;
		}

		if (input_index[2] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Variable Dimensions not found(input_sheet)");
			qCritical() << "column Variable Dimensions not found(input_sheet)";
			return;
		}

		QVector<CellLocation> outputCellLocations = sheet2->getFullCells(&maxRow, &maxCol);
		// 存储单元格数据
		QVector<QVector<QString>> outputCellValues(maxRow, QVector<QString>(maxCol));
		for (const auto &cl : outputCellLocations) {
			int row = cl.row - 1;
			int col = cl.col - 1;
			outputCellValues[row][col] = cl.cell->value().toString();
		}
		//获取Name、Variable Type、Variable Dimensions列的下标
		int output_index[3] = { -1,-1,-1 };//依次是name_index,type_index,size_index
		for (int i = 0; i < outputCellValues[0].size(); i++)
		{
			if (outputCellValues[0][i] == "Name")
				output_index[0] = i;
			else if (outputCellValues[0][i] == "Variable Type")
				output_index[1] = i;
			else if (outputCellValues[0][i] == "Variable Dimensions")
				output_index[2] = i;
		}
		if (output_index[0] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Name not found(output_sheet)");
			qCritical() << "column Name not found(output_sheet)";
			return;
		}

		if (output_index[1] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Variable Type not found(output_sheet)");
			qCritical() << "column Variable Type not found(output_sheet)";
			return;
		}

		if (output_index[2] == -1)
		{
			QMessageBox::critical(nullptr, "CodeGen", "column Variable Dimensions not found(output_sheet)");
			qCritical() << "column Variable Dimensions not found(output_sheet)";
			return;
		}

		//三个函数 生成开头 中间 结尾部分
		process_begin_part(&file, inputCellValues, outputCellValues, input_index, output_index);

		process_middle_part(&file, inputCellValues, outputCellValues, input_index, output_index);

		process_end_part(&file, inputCellValues, outputCellValues, input_index, output_index);
		file.close();
		qDebug() << "Output written to" << output_file_path;
		QMessageBox::information(nullptr, "save tip", "file save to:" + output_file_path);
	}
	/*
	生成代码示例：
	一：
	CSI_Double L04_I_AEROCOMAC_i1 = 0;
	CSI_Double L04_I_AEROCOMAC_i2[23] = { 0 };

	二：
	};
	CSI_Bool Simulation::initialise()
	{
		comacDataStructure = new ComacDataStructure_S;
		comacDataStructure->input_aero = new input_aero_S;
		comacDataStructure->output_aero = new output_aero_S;

	三：
		comacDataStructure->input_aero->L04_I_AEROCOMAC_i2 = (double*)malloc(23 * sizeof(double));

	四：
		SACSCAerodynamicsEntryPoint(comacDataStructure);
		m_Inputs->NPD()->startAllPeriodics();
		m_Outputs->NPD()->startAllPeriodics();
		return TRUE;
	}
	CSI_Bool Simulation::update(CSI_State aState, CSI_Float)
	{
		CSI_Bool lResult = TRUE;
		if ( aState == CSI_State_Running )
		{
			L04_IN_AEROCOMAC_Value input_Value;
			CSI_UInt32 aDataLength = 0;
	*/
	void process_begin_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[])
	{
		// 生成示例中的第一部分

		//读取input表
		for (int i = 1; i < inputCellValues.size(); ++i) { //从第二行开始
			QString name = inputCellValues[i][input_index[0]];
			QString type = inputCellValues[i][input_index[1]];
			QString size = inputCellValues[i][input_index[2]];
			int size_int = getSizeInt(size);
			QMap<QString, string> map = { {"char","CSI_Int8"},{"unsigned char","CSI_UInt8"} ,{"short","CSI_Int16"},{"unsigned short","CSI_UInt16"},{"int","CSI_Int32"},{"unsigned int","CSI_UInt32"},
			{"long long","CSI_Int64"},{"unsigned long long","CSI_UInt64"},{"float","CSI_Float"},{"double","CSI_Double"}, {"bool","CSI_Bool"} };
			if (map.contains(type))
				*file << "\t" << map[type] << " ";
			else
				*file << "\t" << type.toStdString() << " ";

			if (size_int > 1) {
				*file << name.toStdString() << "[" << size_int << "] = { 0 };\n";
			}
			else if (size_int == 1) {
				*file << name.toStdString() << " = 0;\n";
			}
		}

		//生成示例中的第二部分
		*file << "};\n\n";
		*file << "CSI_Bool Simulation::initialise()\n{\n#if LOAD_DLL\n\t//加载库\n\tpDll = loadLibrary(\"SACSCXXX.dll\");\n\n\tif (!pDll) {\n\t\tLOG_ERROR(\"%s\",\"load library fail!\");\n"
			"\t\treturn FALSE;\n\t}\n\tpSACSCEntryPoint = getFunction<SACSCEntryPointFunc>(pDll,\"SACSCEntryPoint\");//获取函数\n"
			"\tif(!pSACSCEntryPoint){\n\t\tLOG_ERROR(\"%s\",\"get function fail!\");\n\t\treturn FALSE;\n\t}\n#endif\n\n";
		*file << "\ts_sacsc = new ComacDataStructure_S;\n\tcomacDataStructure->input_aero = new input_aero_S;\n\tcomacDataStructure->output_aero = new output_aero_S;\n";

		//生成示例中的第三部分
		for (int i = 1; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString type = inputCellValues[i][input_index[1]];
			QString size = inputCellValues[i][input_index[2]];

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
				if (tmp[0] != "1")
				{
					*file << "\tcomacDataStructure->input_aero->" << name.toLower().toStdString() << " = (" << type.toStdString() << "*)malloc("
						<< tmp[0].toStdString() << " * sizeof(" << type.toStdString() << "));\n";
				}
			}
			else if (tmp.size() == 2)
			{
				*file << "\tcomacDataStructure->input_aero->" << name.toLower().toStdString() << " = (" << type.toStdString() << "**)malloc("
					<< tmp[0].toStdString() << " * sizeof(" << type.toStdString() << "*));\n";
				*file << "\tfor (int i=0; i < " << tmp[0].toStdString() << "; i++)\n\t\tcomacDataStructure->input_aero->" << name.toLower().toStdString()
					<< "[i] = (" << type.toStdString() << "*)(malloc(" << tmp[1].toStdString() << " * sizeof(" << type.toStdString() << ")));\n\t}\n\n";
			}
		}

		for (int i = 1; i < outputCellValues.size(); ++i) {
			QString name = outputCellValues[i][output_index[0]];
			QString type = outputCellValues[i][output_index[1]];
			QString size = outputCellValues[i][output_index[2]];

			qDebug() << "size:" << size;
			qDebug() << "output index:" << output_index[1];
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
				if (tmp[0] != "1")
				{
					*file << "\tcomacDataStructure->output_aero->" << name.toLower().toStdString() << " = (" << type.toStdString() << "*)malloc("
						<< tmp[0].toStdString() << " * sizeof(" << type.toStdString() << "));\n";
				}
			}
			else if (tmp.size() == 2)
			{
				*file << "\tcomacDataStructure->outut_aero->" << name.toLower().toStdString() << " = (" << type.toStdString() << "**)malloc("
					<< tmp[0].toStdString() << " * sizeof(" << type.toStdString() << "*));\n";
				*file << "\tfor (int i=0; i < " << tmp[0].toStdString() << "; i++)\n\t\tcomacDataStructure->output_aero->" << name.toLower().toStdString()
					<< "[i] = (" << type.toStdString() << "*)(malloc(" << tmp[1].toStdString() << " * sizeof(" << type.toStdString() << ")));\n\t}\n\n";
			}
		}

		//生成示例中的第四部分
		*file << "\n#if LOAD_DLL\n\tpSACSCEntryPoint(s_sacsc);\n#else\n\tSACSCEntryPoint(s_sacsc);\n#endif\n\n\tm_Inputs->NPD()->startAllPeriodics();\n\tm_Outputs->NPD()->startAllPeriodics();\n\treturn TRUE;\n}\n\n";
		*file << "CSI_Bool Simulation::update(CSI_State aState, CSI_Float)\n{\n";
		*file << "\tCSI_Bool lResult = TRUE;\n\n\tif ( aState == CSI_State_Running )\n\t{\n\n";
		*file << "\t\tIN_Value input_Value;\n"
			<< "\t\tCSI_UInt32 aDataLength = 0;\n\n";
	}
	/*
	生成代码示例：
	五：
			input_Value.L04_I_AEROCOMAC_i1 = m_Inputs->NPD()->L04_I_AEROCOMAC->L04_I_AEROCOMAC_i1->getValue();
			m_Inputs->NPD()->L04_I_AEROCOMAC->L04_I_AEROCOMAC_i2->getArray(23, input_Value.L04_I_AEROCOMAC_i2, &aDataLength);

	六：
			comacDataStructure->input_aero->L04_I_AEROCOMAC_i1 = inputValue.L04_I_AEROCOMAC_i1;
			comacDataStructure->input_aero->L04_I_AEROCOMAC_i2[0] = (inputValue.L04_I_AEROCOMAC_i2)[0];
			comacDataStructure->input_aero->L04_I_AEROCOMAC_i2[1] = (inputValue.L04_I_AEROCOMAC_i2)[1];
	七：
			m_Outputs->NPD()->L04_O_AEROCOMAC->L04_O_AEROCOMAC_o1->setValue(comacDataStructure->output_aero->L04_O_AEROCOMAC_o1);
			m_Outputs->NPD()->L04_O_AEROCOMAC->L04_O_AEROCOMAC_o2->setValue(comacDataStructure->output_aero->L04_O_AEROCOMAC_o2);
			}
			else if ( aState == CSI_State_Paused )
			{
			}
			return lResult;
			}
	*/
	void process_middle_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[])
	{
		//生成示例中的第五部分
		QString inputBusName = "In";
		QStringList input_bus_name_split_value = inputBusName.split('_');
		if (input_bus_name_split_value.size() >= 3) {
			inputBusName = input_bus_name_split_value.mid(0, 3).join('_');
		}

		for (int i = 1; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];

			int size_int = getSizeInt(size);
			// 处理第三列数据，根据大小进行不同的字符串拼接
			if (size_int > 1) {
				*file << "\t\tm_Inputs->NPD()->" << inputBusName.toStdString()
					<< "->" << name.toStdString()
					<< "->getArray(" << size_int << ", input_Value."
					<< name.toStdString() << ", &aDataLength);\n";
			}
			else if (size_int == 1) {
				*file << "\t\tinput_Value." << name.toStdString()
					<< " = m_Inputs->NPD()->" << inputBusName.toStdString()
					<< "->" << name.toStdString() << "->getValue();\n";
			}
		}
		*file << "\n";

		// 生成示例中的第六部分
		for (int i = 1; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];
			if (size == "") size = "1";
			QStringList split_value = name.split('_');
			QString first_col_processed;
			if (split_value.size() >= 3) {
				first_col_processed = split_value.mid(0, 3).join('_');
			}
			else {
				first_col_processed = name;
			}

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
				if (tmp[0] != "1")
				{
					*file << "\t\tfor( int i=0;i<" << tmp[0].toStdString() << "; i++)\n\t\t{\n\t\t\ts_sacsc->input." << name.toLower().toStdString() << "_sacsc[i]=(input_Value." << name.toStdString()
						<< ")[i];\n\t\t}\n\n";
				}
				else if (tmp[0] == "1")
				{
					*file << "\t\ts_sacsc->input." << name.toLower().toStdString() << "_sacsc = input_Value."
						<< name.toStdString() << ";\n";
				}
			}
			else if (tmp.size() == 2)
			{
				*file << "\t\tfor( int i=0;i<" << tmp[0].toStdString() << "; i++){\n\t\t\tfor(int j=0;j<" << tmp[1].toStdString() << ";j++){\n\t\t\t\ts_sacsc->input."
					<< name.toLower().toStdString() << "_sacsc[i][j]=(input_Value." << name.toStdString() << ")[i*" << tmp[1].toStdString() << "+j];\n\t\t\t}\n\t\t}\n\n";
			}
		}
		*file << "\t\t#if LOAD_DLL\n\t\t\tpSACSCEntryPoint(s_sacsc);\n\t\t#else\n\t\t\tSACSCEntryPoint(s_sacsc);\n\t\t#endif\n\n";
		// 生成示例中的第七部分
		QString busName = "Out";
		QStringList bus_name_split_value = busName.split('_');
		if (bus_name_split_value.size() >= 3) {
			busName = bus_name_split_value.mid(0, 3).join('_');
		}
		for (int i = 1; i < outputCellValues.size(); ++i) {
			QString name = outputCellValues[i][output_index[0]];
			QString size = outputCellValues[i][output_index[2]];
			QVector<QString> tmp;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				tmp.push_back(match.captured(0));  // 获取匹配到的数字
			}
			if (tmp.size() == 1 || tmp.size() == 0)
			{
				if (tmp.size() == 0 || tmp[0] == "1")
				{
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setValue(s_sacsc->output." << name.toLower().toStdString() << "_sacsc);\n";
				}
				else if (tmp[0] != "1")
				{
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setArray(s_sacsc->output." << name.toLower().toStdString() << "_sacsc," << tmp[0].toStdString() << ");\n";
				}
			}
			else if (tmp.size() == 2)
			{

				*file << "\t\t\tm_Outputs->NPD()->" << busName.toStdString()
					<< "->" << name.toStdString()
					<< "->setArray(s_sacsc->output." << name.toLower().toStdString() << "_sacsc[i]," << tmp[1].toInt()*tmp[0].toInt() << ");\n";
			}
		}

		*file << "\t}\n\telse if ( aState == CSI_State_Paused )\n\t{\n\n\t}\n\n\treturn lResult;\n}\n\n";
	}
	void process_end_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[])
	{
		*file << "CSI_Bool Simulation::shutdown()\n{\n#if LOAD_DLL\n\tunloadLibrary(pDll);\n#endif\n";

		//读取input表 释放相关内存
		for (int i = 1; i < inputCellValues.size(); ++i) { // 假设第一行是表头，从第二行开始
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];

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
				if (tmp[0] != "1")
				{
					*file << "\tfree(comacDataStructure->input_aero->" << name.toLower().toStdString() << ");\n";
				}
			}
			else if (tmp.size() == 2)
			{
				*file << "\tfor (int i=0; i < " << tmp[0].toStdString() << "; i++)\n\t\tfree(comacDataStructure->input_aero->" << name.toLower().toStdString()
					<< "[i]);\n\t}\n";
				*file << "\tfree(comacDataStructure->input_aero->" << name.toLower().toStdString() << ");\n\n";
			}
		}

		//读取output表 释放相关内存
		for (int i = 1; i < outputCellValues.size(); ++i) { // 假设第一行是表头，从第二行开始
			QString name = outputCellValues[i][output_index[0]];
			QString size = outputCellValues[i][output_index[2]];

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
				if (tmp[0] != "1")
				{
					*file << "\tfree(comacDataStructure->output_aero->" << name.toLower().toStdString() << ");\n";
				}
			}
			else if (tmp.size() == 2)
			{
				*file << "\tfor (int i=0; i < " << tmp[0].toStdString() << "; i++)\n\t\tfree(comacDataStructure->output_aero->" << name.toLower().toStdString()
					<< "[i]);\n\t}\n";
				*file << "\tfree(comacDataStructure->output_aero->" << name.toLower().toStdString() << ");\n\n";
			}
		}

		*file << "\tdelete comacDataStructure->input_aero;\n\tdelete comacDataStructure->output_aero;\n\tdelete s_sacsc;\n\treturn TRUE;\n}\n\n";
		//save函数
		*file << "CSI_Bool Simulation::save(CSI_ParticipantHandle aParticipantHandle)\n{\n\treturn TRUE;\n}\n\n";
		*file << "CSI_Bool Simulation::restore(CSI_ParticipantHandle aParticipantHandle)\n{\n\treturn TRUE;\n}";
	}
}