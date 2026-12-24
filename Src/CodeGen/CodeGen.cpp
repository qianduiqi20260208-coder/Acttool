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
	// 从紧挨在变量前面的注释中推断指针“数组”的维度
	static QString inferDimFromComments(const QStringList& commentLines)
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

	QString findModelByHeader(const QString& headerFileName);
	void loadModelIni(const QString& iniPath);
	/*
	Description:分别生成开头、中间、结尾三个部分（兼容旧代码的做法）
	Parameter:
	@file 输出文件的指针
	@inputCellValues 保存input表格单元格数据的二维数组
	@outputCellValues 保存output表格单元格数据的二维数组
	@input_index 保存input表中name,type,size字段下标的数组
	@output_index 保存output表中name,type,size字段下标的数组
	@modelInfo 配置文件里保存的生成代码会用到的模型信息
	*/


	void process_begin_part(std::ofstream* file, 
		QVector<QVector<QString>> inputCellValues, 
		QVector<QVector<QString>> outputCellValues, 
		int input_index[], 
		int output_index[],
		ModelInfo* modelInfo);
	void process_middle_part(std::ofstream* file, 
		QVector<QVector<QString>> inputCellValues, 
		QVector<QVector<QString>> outputCellValues, 
		int input_index[], 
		int output_index[],
		ModelInfo* modelInfo);
	void process_end_part(std::ofstream* file, 
		QVector<QVector<QString>> inputCellValues, 
		QVector<QVector<QString>> outputCellValues, 
		int input_index[], 
		int output_index[],
		ModelInfo* modelInfo);
	void parseStructs(const QString& filepath,
		QVector<QVector<QString>>& inputCellValues,
		QVector<QVector<QString>>& outputCellValues);

	//获取数组的大小
	int getSizeInt(QString size);
	/*
	Description:读取excel中的数据，自动生成代码
	Parameter:
	@file_path 需要读取excel的路径
	*/

	CODEGEN_EXPORT void process_excel(QString file_path)
	{
		// 创建一个保存文件的对话框
		QString output_file_path = QFileDialog::getSaveFileName(
			nullptr,                          // 父窗口，nullptr表示没有父窗口
			"select file location",             // 对话框标题
			"Simulation.cpp",                               // 初始目录，可以为空
			"Output Files (Simulation.cpp)" // 过滤器，指定显示的文件类型
		);
		
		if (output_file_path == "")
		{
			return;
		}

		std::ofstream file(output_file_path.toStdString());

		
		QFileInfo info(file_path);
		QString headerFileName = info.fileName();   // 不带路径
		QString suffix = info.suffix();   // 例如 "h" / "xlsx"

		loadModelIni("cfg/model.ini");
		QString model = findModelByHeader(headerFileName);

		//使用R"()"填入原始字面量
		file << R"(
#include "Simulation.h"
#include "Logger.h"
)";
		if (suffix == "h")
			file << "#include \"" << headerFileName.toStdString() << "\"\n";
		else if (suffix == "xlsx")
		{
			file << "#include \"" << modelMap[model].header_name.toStdString() << "\"\n";
		}

		file << R"(
#ifdef __linux__
__attribute__((visibility("default"))))";


		if (model != "")
		{
			file << modelMap[model].linux_entry_fuction.toStdString();
		}
		else {
			file << "void SACSCEntryPoint(DataStructure*);";
		}


		file << R"(
#endif

#ifndef __linux__
#define LOAD_DLL 1
#include "LoadLibray.h"
#else
#define LOAD_DLL 0
#endif

#if LOAD_DLL
void* pDll = nullptr;

typedef void(*SACSCEntryPointFunc)()";
		

		if (model != "")
		{
			file << modelMap[model].outside.toStdString();
			file << R"(*);
SACSCEntryPointFunc pSACSCEntryPoint = nullptr;
#endif
)";
			file << modelMap[model].outside.toStdString();
			file<<R"(* s_sacsc;

struct IN_Value
{
)";  // 注意这里结束
		}
		else {
			file << R"(DataStructure*);
			
SACSCEntryPointFunc pSACSCEntryPoint = nullptr;
#endif
DataStructure* s_sacsc;

struct IN_Value
{
)";  // 注意这里结束
		}

		if (suffix == "h")
		{
			QVector<QVector<QString>> inputCellValues;
			//指定Name、Variable Type、Variable Dimensions列的下标
			int input_index[3] = { 0 , 1 , 2 };//依次是name_index,type_index,size_index

			QVector<QVector<QString>> outputCellValues;
			//指定Name、Variable Type、Variable Dimensions列的下标
			int output_index[3] = { 0 , 1 , 2 };

			parseStructs(file_path, inputCellValues, outputCellValues);

			if (inputCellValues.empty() || outputCellValues.empty())
			{
				QMessageBox::information(nullptr, "", "format error(input struct begin with \"typedef struct input_xxx_S{\"、 end with \"}input_xxx_S;\",output struct begin with \"typedef struct output_xxx_S{\"、 end with \"}output_xxx_S;\"  ) or file is empty!");
			}

			if (model == "")
			{
				QMessageBox::information(nullptr, "", "model info (dllName functionName etc.) is null,please set model info or use default set,the releative path is root of cotest and file is cfg/model.ini");
				process_begin_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
				process_middle_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
				process_end_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
			}
			else {
				process_begin_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
				process_middle_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
				process_end_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
			}

			file.close();
			qDebug() << "Output written to" << output_file_path;
			QMessageBox::information(nullptr, "save tip", "file save to:" + output_file_path);
		}
		else if(suffix == "xlsx"){

			// 打开 Excel 文件
			Document xlsxDoc(file_path);
			if (!xlsxDoc.isLoadPackage()) {
				QMessageBox::information(nullptr,"", "Failed to load Excel file");
				return;
			}

			// 读取 'Inputs' 工作表
			Worksheet *sheet1 = static_cast<Worksheet *>(xlsxDoc.sheet("Inputs"));
			if (sheet1 == nullptr) {
				QMessageBox::critical(nullptr, "CodeGen", "'Inputs' sheet not found!");
				return;
			}
			// 读取 'Outputs' 工作表
			Worksheet *sheet2 = static_cast<Worksheet *>(xlsxDoc.sheet("Outputs"));
			if (sheet2 == nullptr) {
				QMessageBox::critical(nullptr, "CodeGen", "'Outputs' sheet not found!");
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

			if (!inputCellValues.isEmpty()) {
				inputCellValues.remove(0);
			}


			if (input_index[0] == -1 || input_index[1] == -1 || input_index[2] == -1)
			{
				QMessageBox::critical(nullptr, "CodeGen", "column Name or Variable Type or Variable Dimensions not found(input_sheet)");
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

			if (!outputCellValues.isEmpty()) {
				outputCellValues.remove(0);
			}

			if (output_index[0] == -1 || output_index[1] == -1 || output_index[2] == -1)
			{
				QMessageBox::critical(nullptr, "CodeGen", "column Name or Variable Type or Variable Dimensions not found(output_sheet)");
				return;
			}

			if (model == "")
			{
				process_begin_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
				process_middle_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
				process_end_part(&file, inputCellValues, outputCellValues, input_index, output_index, nullptr);
			}
			else {
				process_begin_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
				process_middle_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
				process_end_part(&file, inputCellValues, outputCellValues, input_index, output_index, &modelMap[model]);
			}

			file.close();
			qDebug() << "Output written to" << output_file_path;
			QMessageBox::information(nullptr, "save tip", "file save to:" + output_file_path);

		}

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
		s_sacsc = new s_sacsc_S;
		s_sacsc->input_aero = new input_aero_S;
		s_sacsc->output_aero = new output_aero_S;

	三：
		s_sacsc->input_aero->L04_I_AEROCOMAC_i2 = (double*)malloc(23 * sizeof(double));

	四：
		SACSCAerodynamicsEntryPoint(s_sacsc);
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
	/*
		读取头文件中的结构体，然后转换成表格的形式
	*/
	

	void process_begin_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[], ModelInfo* modelInfo)
	{

		//读取input表
		for (int i = 0; i < inputCellValues.size(); ++i) { 
			QString name = inputCellValues[i][input_index[0]];
			QString type = inputCellValues[i][input_index[1]];
			QString size = inputCellValues[i][input_index[2]];
			int size_int = getSizeInt(size);
			QMap<QString, string> map = { {"char","CSI_Int8"},{"unsigned char","CSI_UInt8"} ,{"short","CSI_Int16"},{"unsigned short","CSI_UInt16"},{"int","CSI_Int32"},{"unsigned int","CSI_UInt32"},
			{"long long","CSI_Int64"},{"unsigned long long","CSI_UInt64"},{"float","CSI_Float"},{"double","CSI_Double"}, {"bool","CSI_Bool"} };

			type = type.remove("*");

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

		*file << R"(
};

CSI_Bool Simulation::initialise()
{
#if LOAD_DLL
    //加载库
    pDll = loadLibrary(")";

		if (modelInfo)
		{
			*file << modelInfo->windowsLib.toStdString();
		}

		*file << R"(");

	if (!pDll) {
		LOG_ERROR("%s","load library fail!");
		return FALSE;
	}

	pSACSCEntryPoint = getFunction<SACSCEntryPointFunc>(pDll,")";
		if (modelInfo)
		{
			*file << modelInfo->win_entry_fuction_name.toStdString();
		}

		*file << R"("); //获取函数

	if (!pSACSCEntryPoint) {
		LOG_ERROR("%s","get function fail!");
		return FALSE;
	}
#endif

    s_sacsc = new )"; 
		if (modelInfo)
		{
			*file << modelInfo->outside.toStdString() <<";\n";
		}
		else {
			*file << "OutSideStructure;\n";
		}

		if (modelInfo && modelInfo->input_type.contains("*"))
		{
			std::string tmp = modelInfo->input_type.toStdString();
			std::string input_type = tmp.substr(0, tmp.size() - 1);

			*file << "	s_sacsc->" << modelInfo->input_name.toStdString() << " = new " << input_type << ";\n";
		}

		if (modelInfo && modelInfo->output_type.contains("*"))
		{
			std::string tmp = modelInfo->output_type.toStdString();
			std::string output_type = tmp.substr(0, tmp.size() - 1);
			*file << "	s_sacsc->" << modelInfo->output_name.toStdString() << " = new " << output_type << ";\n";
		}


		for (int i = 0; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString type = inputCellValues[i][input_index[1]];
			QString size = inputCellValues[i][input_index[2]];

			QVector<QString> array_dimension;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				array_dimension.push_back(match.captured(0));  // 获取匹配到的数字
			}


			if(type.contains("*")){
				type = type.remove("*");

				if (array_dimension.size() == 1)
				{

					if (array_dimension[0] != "1")
					{
						*file << "\ts_sacsc->";
						if (modelInfo)
						{
							*file << modelInfo->input_name.toStdString();
							if (modelInfo->input_type.contains("*")) {
								*file << "->";
							}
							else {
								*file << ".";
							}
						}
						else {
							*file << "input.";
						}
						*file << name.toStdString() << " = (" << type.toStdString() << "*)malloc("
							<< "%1 * sizeof(" << type.toStdString() << "));\n";
					}
				}
				else if (array_dimension.size() == 2)
				{
					*file << "\ts_sacsc->";
					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();
						if (modelInfo->input_type.contains("*")) {
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "input.";
					}

					*file << name.toStdString() << " = (" << type.toStdString() << "**)malloc("
						<< array_dimension[0].toStdString() << " * sizeof(" << type.toStdString() << "*));\n";
					*file << "\tfor (int i=0; i < %1" << "; i++){\n\t\ts_sacsc->";
					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();
						if (modelInfo->input_type.contains("*")) {
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "input.";
					}
					*file << name.toStdString()
						<< "[i] = (" << type.toStdString() << "*)(malloc( %1"<< " * sizeof(" << type.toStdString() << ")));\n\t}\n\n";
				}
			}
		}

		for (int i = 0; i < outputCellValues.size(); ++i) {
			QString name = outputCellValues[i][output_index[0]];
			QString type = outputCellValues[i][output_index[1]];
			QString size = outputCellValues[i][output_index[2]];

			qDebug() << "size:" << size;
			qDebug() << "output index:" << output_index[1];
			QVector<QString> array_dimensions;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				array_dimensions.push_back(match.captured(0));  // 获取匹配到的数字
			}


			if (type.contains("*")) { 
				type = type.remove("*");

				if (array_dimensions.size() == 1)
				{
					if (array_dimensions[0] != "1")
					{
						*file << "\ts_sacsc->";
						if (modelInfo)
						{
							*file << modelInfo->output_name.toStdString();
							if (modelInfo->output_type.contains("*")) {
								*file << "->";
							}
							else {
								*file << ".";
							}
						}
						else {
							*file << "output.";
						}
						*file << name.toStdString() << " = (" << type.toStdString() << "*)malloc("
							<< array_dimensions[0].toStdString() << " * sizeof(" << type.toStdString() << "));\n";
					}
				}
				else if (array_dimensions.size() == 2)
				{
					*file << "\ts_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();
						if (modelInfo->output_type.contains("*")) {
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "output.";
					}

					*file << name.toStdString() << " = (" << type.toStdString() << "**)malloc("
						<< array_dimensions[0].toStdString() << " * sizeof(" << type.toStdString() << "*));\n";
					*file << "\tfor (int i=0; i < %1" << "; i++){\n\t\ts_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();
						if (modelInfo->output_type.contains("*")) {
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "output.";
					}

					*file << name.toStdString()
						<< "[i] = (" << type.toStdString() << "*)(malloc( %1" << " * sizeof(" << type.toStdString() << ")));\n\t}\n\n";
				}
				else {



				}
			}
			
		}

		//生成示例中的第四部分
		*file << "\n#if LOAD_DLL\n\tpSACSCEntryPoint(s_sacsc);\n#else\n\t"; 
		if(modelInfo){
			*file << modelInfo->win_entry_fuction_name.toStdString();
		}
		else {
			*file << "SACSCEntryPoint";
		}

		*file << "(s_sacsc);\n#endif\n\n\tm_Inputs->NPD()->startAllPeriodics();\n\tm_Outputs->NPD()->startAllPeriodics();\n\treturn TRUE;\n}\n\n";
		*file << "CSI_Bool Simulation::update(CSI_State aState, CSI_Float)\n{\n";
		*file << "\tCSI_Bool lResult = TRUE;\n\n\tif ( aState == CSI_State_Running )\n\t{\n\n";
		*file << "\t\tIN_Value input_Value;\n"
			<< "\t\tCSI_UInt32 aDataLength = 0;\n\n";
	}
	/*
	生成代码示例：

	input_Value.L04_I_AEROCOMAC_i1 = m_Inputs->NPD()->L04_I_AEROCOMAC->L04_I_AEROCOMAC_i1->getValue();
	m_Inputs->NPD()->L04_I_AEROCOMAC->L04_I_AEROCOMAC_i2->getArray(23, input_Value.L04_I_AEROCOMAC_i2, &aDataLength);


	s_sacsc->input_aero->L04_I_AEROCOMAC_i1 = inputValue.L04_I_AEROCOMAC_i1;
	s_sacsc->input_aero->L04_I_AEROCOMAC_i2[0] = (inputValue.L04_I_AEROCOMAC_i2)[0];
	s_sacsc->input_aero->L04_I_AEROCOMAC_i2[1] = (inputValue.L04_I_AEROCOMAC_i2)[1];

	m_Outputs->NPD()->L04_O_AEROCOMAC->L04_O_AEROCOMAC_o1->setValue(s_sacsc->output_aero->L04_O_AEROCOMAC_o1);
	m_Outputs->NPD()->L04_O_AEROCOMAC->L04_O_AEROCOMAC_o2->setValue(s_sacsc->output_aero->L04_O_AEROCOMAC_o2);
	}
	else if ( aState == CSI_State_Paused )
	{
	}
	return lResult;
	}
	*/
	void process_middle_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[], ModelInfo* modelInfo)
	{
		QString inputBusName = "In";
		QStringList input_bus_name_split_value = inputBusName.split('_');
		if (input_bus_name_split_value.size() >= 3) {
			inputBusName = input_bus_name_split_value.mid(0, 3).join('_');
		}

		for (int i = 0; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];

			QString type = inputCellValues[i][input_index[1]];

			int size_int = getSizeInt(size);

			if (size_int > 1) {

				if (type.count("*") == 2) {
					*file << "\t\tm_Inputs->NPD()->" << inputBusName.toStdString()
						<< "->" << name.toStdString()
						<< "->getArray( %1 * %1" << ", input_Value."
						<< name.toStdString() << ", &aDataLength);\n";
				}
				else if (type.count("*") == 1) {
					*file << "\t\tm_Inputs->NPD()->" << inputBusName.toStdString()
						<< "->" << name.toStdString()
						<< "->getArray( %1" << ", input_Value."
						<< name.toStdString() << ", &aDataLength);\n";
				}
				else {
					*file << "\t\tm_Inputs->NPD()->" << inputBusName.toStdString()
						<< "->" << name.toStdString()
						<< "->getArray(" << size_int << ", input_Value."
						<< name.toStdString() << ", &aDataLength);\n";
				}

			}
			else if (size_int == 1) {
				*file << "\t\tinput_Value." << name.toStdString()
					<< " = m_Inputs->NPD()->" << inputBusName.toStdString()
					<< "->" << name.toStdString() << "->getValue();\n";
			}
		}
		*file << "\n";


		for (int i = 0; i < inputCellValues.size(); ++i) {
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];
			QString type = inputCellValues[i][input_index[1]];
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
					if (type.contains("*")) {
						*file << "\t\tfor( int i=0;i<  %1" << "; i++)\n\t\t{\n\t\t\ts_sacsc->";
					}
					else {
						*file << "\t\tfor( int i=0;i<" << tmp[0].toStdString() << "; i++)\n\t\t{\n\t\t\ts_sacsc->";
					}
					


					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();

						if (modelInfo->input_type.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}

					}
					else {
						*file << "input.";
					}


						*file << name.toLower().toStdString() << "[i] = (input_Value." << name.toStdString()
						<< ")[i];\n\t\t}\n\n";
				}
				else if (tmp[0] == "1")
				{
					*file << "\t\ts_sacsc->";
					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();
						if (modelInfo->input_type.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "input.";
					}


						*file << name.toLower().toStdString() << " = input_Value."
						<< name.toStdString() << ";\n";
				}
			}
			else if (tmp.size() == 2)
			{
				if (type.contains("*")) {
					*file << "\t\tfor( int i=0;i< %1" << "; i++){\n\t\t\tfor(int j=0;j< %1" << ";j++){\n\t\t\t\ts_sacsc->";

				}
				else {
					*file << "\t\tfor( int i=0;i<" << tmp[0].toStdString() << "; i++){\n\t\t\tfor(int j=0;j<" << tmp[1].toStdString() << ";j++){\n\t\t\t\ts_sacsc->";

				}
				if (modelInfo)
				{
					*file << modelInfo->input_name.toStdString();

					if (modelInfo->input_type.contains("*"))
					{
						*file << "->";
					}
					else {
						*file << ".";
					}
				}
				else {
					*file << "input.";
				}

					*file<< name.toLower().toStdString() << "[i][j]=(input_Value." << name.toStdString() << ")[i*" << tmp[1].toStdString() << "+j];\n\t\t\t}\n\t\t}\n\n";
			}
		}
		*file << "\t\t#if LOAD_DLL\n\t\t\tpSACSCEntryPoint(s_sacsc);\n\t\t#else\n\t\t\t"; 

		if (modelInfo) {
			*file << modelInfo->win_entry_fuction_name.toStdString();
		}
		else {
			*file << "SACSCEntryPoint";
		}

		*file << "(s_sacsc);\n\t\t#endif\n\n";

		QString busName = "Out";
		QStringList bus_name_split_value = busName.split('_');
		if (bus_name_split_value.size() >= 3) {
			busName = bus_name_split_value.mid(0, 3).join('_');
		}
		for (int i = 0; i < outputCellValues.size(); ++i) {
			QString name = outputCellValues[i][output_index[0]];
			QString size = outputCellValues[i][output_index[2]];
			QString type = outputCellValues[i][output_index[1]];
			QVector<QString> array_dimensions;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				array_dimensions.push_back(match.captured(0));  // 获取匹配到的数字
			}



			if (array_dimensions.size() == 1 || array_dimensions.size() == 0)
			{
				if (array_dimensions.size() == 0 || array_dimensions[0] == "1")
				{
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setValue(s_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();
						if (modelInfo->output_type.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "output.";
					}

						*file << name.toLower().toStdString() << "); \n";
				}
				else if (array_dimensions[0] != "1")
				{
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setArray(s_sacsc->";
					
					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();

						if (modelInfo->output_type.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}

					}
					else {
						*file << "output.";
					}

					if (type.contains("*")) {
						*file << name.toStdString() << ", %1" << "); \n";

					}
					else {
						*file << name.toLower().toStdString() << ", " << array_dimensions[0].toStdString() << "); \n";

					}
				}
			}
			else if (array_dimensions.size() == 2)
			{
				if (type.contains("*")) {
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setArray(s_sacsc->";
				}
				else {
					*file << "\t\tm_Outputs->NPD()->" << busName.toStdString()
						<< "->" << name.toStdString()
						<< "->setArray(("<<type.toStdString()<<"*)s_sacsc->";
				}

				
				if (modelInfo)
				{
					*file << modelInfo->output_name.toStdString();

					if (modelInfo->output_type.contains("*"))
					{
						*file << "->";
					}
					else {
						*file << ".";
					}
				}
				else {
					*file << "output.";
				}

				if (type.contains("*")) {
					*file << name.toStdString() << ", %1 * %1" << "); \n";

				}
				else {
					*file << name.toLower().toStdString() << ", " << array_dimensions[1].toInt()*array_dimensions[0].toInt() << "); \n";
				}

			}
		}

		*file << "\t}\n\telse if ( aState == CSI_State_Paused )\n\t{\n\n\t}\n\n\treturn lResult;\n}\n\n";
	}

	/*
	CSI_Bool Simulation::shutdown()
	{
	#if LOAD_DLL
		unloadLibrary(pDll);
	#endif
		delete s_sacsc->input_test;
		delete s_sacsc->output_test;
		delete s_sacsc;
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
	void process_end_part(std::ofstream* file, QVector<QVector<QString>> inputCellValues, QVector<QVector<QString>> outputCellValues, int input_index[], int output_index[], ModelInfo* modelInfo)
	{
		*file << "CSI_Bool Simulation::shutdown()\n{\n#if LOAD_DLL\n\tunloadLibrary(pDll);\n#endif\n";

		//读取input表 释放相关内存
		for (int i = 0; i < inputCellValues.size(); ++i) { // 假设第一行是表头，从第二行开始
			QString name = inputCellValues[i][input_index[0]];
			QString size = inputCellValues[i][input_index[2]];
			QString type = inputCellValues[i][input_index[1]];			QVector<QString> array_dimensions;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				array_dimensions.push_back(match.captured(0));  // 获取匹配到的数字
			}

			if (type.contains("*"))
			{
				if (array_dimensions.size() == 1)
				{
					if (array_dimensions[0] != "1")
					{
						*file << "\tfree(s_sacsc->";

						if (modelInfo)
						{
							*file << modelInfo->input_name.toStdString();
							if (modelInfo->input_name.contains("*"))
							{
								*file << "->";
							}
							else {
								*file << ".";
							}
						}
						else {
							*file << "input.";
						}

						*file << name.toStdString() << "); \n";
					}
				}
				else if (array_dimensions.size() == 2)
				{
					*file << "\tfor (int i=0; i < %1" << "; i++){\n\t\tfree(s_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();
						if (modelInfo->input_name.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "input.";
					}

					*file << name.toStdString()
						<< "[i]);\n\t}\n";
					*file << "\tfree(s_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->input_name.toStdString();
						if (modelInfo->input_name.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "input.";
					}

					*file << name.toStdString() << "); \n\n";
				}
			}
			
		}

		//读取output表 释放相关内存
		for (int i = 0; i < outputCellValues.size(); ++i) { // 假设第一行是表头，从第二行开始
			QString name = outputCellValues[i][output_index[0]];
			QString size = outputCellValues[i][output_index[2]];
			QString type = outputCellValues[i][output_index[1]];

			QVector<QString> array_dimensions;
			QRegularExpression re("\\d+");   // 匹配数字的正则表达式 (\d+ 匹配一个或多个数字)
			QRegularExpressionMatchIterator j = re.globalMatch(size);  // 迭代所有匹配项
			// 遍历并输出所有匹配的数字
			while (j.hasNext()) {
				QRegularExpressionMatch match = j.next();
				array_dimensions.push_back(match.captured(0));  // 获取匹配到的数字
			}

			if(type.contains("*")){
			
				if (array_dimensions.size() == 1)
				{
					if (array_dimensions[0] != "1")
					{
						*file << "\tfree(s_sacsc->";

						if (modelInfo)
						{
							*file << modelInfo->output_name.toStdString();
							if (modelInfo->output_name.contains("*"))
							{
								*file << "->";
							}
							else {
								*file << ".";
							}
						}
						else {
							*file << "output.";
						}

						*file << name.toStdString() << "); \n";
					}
				}
				else if (array_dimensions.size() == 2)
				{
					*file << "\tfor (int i=0; i < %1" << "; i++){\n\t\tfree(s_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();
						if (modelInfo->output_name.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "output.";
					}

					*file << name.toStdString()
						<< "[i]);\n\t}\n";
					*file << "\tfree(s_sacsc->";

					if (modelInfo)
					{
						*file << modelInfo->output_name.toStdString();
						if (modelInfo->output_name.contains("*"))
						{
							*file << "->";
						}
						else {
							*file << ".";
						}
					}
					else {
						*file << "output.";
					}

					*file << name.toStdString() << "); \n\n";
				}
			}
			
		}

		if (modelInfo)
		{
			if (modelInfo->input_type.contains("*")) {
				*file << "\tdelete s_sacsc->";

				*file << modelInfo->input_name.toStdString() << ";\n";
			}
			if (modelInfo->output_type.contains("*")) {
				*file << "\tdelete s_sacsc->";

				*file << modelInfo->output_name.toStdString() << ";\n";
			}
		}

		*file << "\tdelete s_sacsc;\n\treturn true;\n}\n\n";

		//save函数
		*file << "CSI_Bool Simulation::save(CSI_ParticipantHandle aParticipantHandle)\n{\n\treturn TRUE;\n}\n\n";
		*file << "CSI_Bool Simulation::restore(CSI_ParticipantHandle aParticipantHandle)\n{\n\treturn TRUE;\n}";
	}

	void parseStructs(const QString& filepath,
		QVector<QVector<QString>>& inputCellValues,
		QVector<QVector<QString>>& outputCellValues)
	{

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



	void loadModelIni(const QString& iniPath)
	{
		// 1. 文件是否存在
		QFileInfo fi(iniPath);
		if (!fi.exists()) {
			//QMessageBox::information(nullptr, "", "cfg/model.ini file not exist!");
			return;
		}

		QSettings ini(iniPath, QSettings::IniFormat);

		ini.setIniCodec("UTF-8");

		QStringList groups = ini.childGroups();

		for (auto& group : groups)
		{
			ini.beginGroup(group);

			ModelInfo info;
			info.linux_entry_fuction = ini.value("linux_entry_fuction").toString();
			info.win_entry_fuction_name = ini.value("win_entry_fuction_name").toString();
			info.windowsLib = ini.value("windows_library").toString();
			info.outside = ini.value("outside").toString();
			info.input_type = ini.value("input_type").toString();
			info.output_type = ini.value("output_type").toString();
			info.input_name = ini.value("input_name").toString();
			info.output_name = ini.value("output_name").toString();
			info.header_name = ini.value("header_name").toString();

			modelMap[group] = info;

			ini.endGroup();
		}
	}

	QString findModelByHeader(const QString& headerFileName)
	{
		QString lower = headerFileName.toLower();

		for (auto it = modelMap.begin(); it != modelMap.end(); ++it)
		{
			if (lower.contains(it.key()))   // 关键逻辑
			{
				return it.key();
			}
		}

		return "";  // 没找到
	}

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

}