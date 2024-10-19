#pragma once
/*****************************************************************************/
/**
* \file       smoothlin.h
* \author     Zehui Wang
* \date       2024/10/17
* \version    TingSn3D V1.0
* \brief      模型处理头文件
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/
#include <QVector>

namespace ac 
{
/*****************************************************************************/
/**
* \author     Zehui Wang
* \date       2024/10/17
* \brief      传入ECG数据，生成平滑后的ECG信号
* \param[in]  input_ecg    传入的ECG信号 
* \param[in]  window_size  窗口大小
* \return     R波的index，无0
* \remarks    其它信息
******************************************************************************/
//#define DEBUG_AC
    void SmoothECGSignal(QVector<short>& input_ecg, QVector<short>& output_ecg, int window_size);
    int checkIndexForRwave(QVector<short>& input_ecg, int front_ref_len, int voltage_threshold);
}
