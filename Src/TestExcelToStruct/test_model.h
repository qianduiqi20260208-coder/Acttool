#ifndef TEST_MODEL_H
#define TEST_MODEL_H

#include <stdint.h>

#pragma region Input_Struct

// ================================
//   输入结构体
// ================================
typedef struct input_test_S
{
    // ------- 普通变量 -------
    double delta_time;
    float angle_deg;
    int flag_mode;

    // ------- 静态一维数组 -------
    float static_arr1[3];
    double static_arr2[5];

    // ------- 静态二维数组 -------
    int static_mat1[2][4];
    double static_mat2[3][3];

    // ------- 指针一维数组（由注释决定大小）-------
    // [0] : left tank
    // [1] : right tank
    // [2] : center tank
    float* fuel_level_f4;

    // [0] : nose gear
    // [1] : left gear
    // [2] : right gear
    unsigned char* gear_status_l1;

    // ------- 指针二维数组（由注释决定大小）-------
    // [0][0] : Engine 1, Left
    // [0][1] : Engine 1, Right
    // [1][0] : Engine 2, Left
    // [1][1] : Engine 2, Right
    double** engine_temp_f8;

    // ------- 另一种二维 -------
    // [0][0] : Tire 1, Pres Left
    // [0][1] : Tire 1, Pres Right
    // [1][0] : Tire 2, Pres Left
    // [1][1] : Tire 2, Pres Right
    // [2][0] : Tire 3, Pres Left
    // [2][1] : Tire 3, Pres Right
    float** tire_pressure_f4;

    // ------- 指针但无注释（视为 size=1）-------
    float* pointer_no_dim;
    double** pointer2_no_dim;

    // ------- C 风格字符数组 -------
    char name_str[32];

    // ------- 嵌套注释测试 -------
    // random useless comment
    // please ignore me
    int debug_value;

#pragma endregion

} input_test_S;

#pragma region Output_Struct

// ================================
//   输出结构体
// ================================
typedef struct output_test_S
{
    // 普通输出
    float out_angle;
    double out_time;

    // 静态数组输出
    float out_static1[4];
    unsigned char out_static2[10];

    // [0] : Engine 1 torque
    // [1] : Engine 2 torque
    float* out_torque_f4;

    // [0][0] : Wing L, Slat 1
    // [0][1] : Wing L, Slat 2
    // [1][0] : Wing R, Slat 1
    // [1][1] : Wing R, Slat 2
    double** out_slat_pos_f8;


} output_test_S;

#pragma endregion

#endif // TEST_MODEL_H
