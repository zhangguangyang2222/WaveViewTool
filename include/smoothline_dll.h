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
#include "dll.h"
#include <QVector>

namespace ac {

#ifdef __cplusplus
    extern "C" {
#endif

/*****************************************************************************/
/**
* \author     Zehui Wang
* \date       2024/10/17
* \brief      传入ECG数据，生成平滑后的ECG信号
* \param[in]  input_ecg    传入的ECG信号 
* \param[in]  window_size  窗口大小
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void SmoothECGSignal(QVector<short> &input_ecg, int window_size);

#ifdef __cplusplus
    }
#endif

} // ac
