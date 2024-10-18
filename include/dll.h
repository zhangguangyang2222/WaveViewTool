/*****************************************************************************/
/**
* \file       dll.h
* \author     Fanghua Guo
* \date       2024/08/20
* \version    TingSn3D V1.0
* \brief
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/

#ifndef DLL_H
#define DLL_H


#ifdef DLL_EXPORT
#define DLL_API __declspec(dllexport)
#else
#define DLL_API __declspec(dllimport)
#endif





#endif // DLL_DEFS_H
