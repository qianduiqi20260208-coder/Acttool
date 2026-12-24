#pragma once

#include "exceltostruct_global.h"
#include <QPlainTextEdit>
#include <QString>

/*
    description:S
    1.设置生成类型（只导出input、只导出output、全部导出）
    2.设置excel路径
*/
EXCELTOSTRUCT_EXPORT QWidget* getWidget();
/*
    description:点击按钮获取结构体字符串
    @parameter str: 保存生成的结构体
    return value:	0 成功
                    1 加载excel文件失败
                    2 找不到Inputs工作表
                    3 没有设置生成类型
                    4 找不到Outputs工作表
                    5 找不到Name字段
                    6 找不到Variable Type字段
                    7 找不到Variable Dimensions字段
                    8 没有选择文件
*/
EXCELTOSTRUCT_EXPORT int getStruct(QString& str);