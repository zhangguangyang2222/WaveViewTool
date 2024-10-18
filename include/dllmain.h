/*****************************************************************************/
/**
* \file       dllmain.h
* \author     Fanghua Guo
* \date       2024/08/20
* \version    TingSn3D V1.0
* \brief
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/
#ifndef DLL_MAIN_H
#define DLL_MAIN_H

#include "dll.h"


namespace ac {

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      注册dll日志的回调函数
* \param[in]  level    日志级别，debug/info/warning/error/fatal
* \param[in]  msg      写入日志的信息
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void registerDllLogCallback(void (*func)(int level, const char *msg));


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      设置图片的扫秒角度
* \param[in]  angle    取值80或90
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void setImageScanAngle(int angle);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      设置是否使用国产ndi
* \param[in]  isChina    取值true/false
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void setChinaNdiFlag(bool isChina);


#ifdef __cplusplus
}
#endif


} // ac

#endif // DLL_MAIN_H
