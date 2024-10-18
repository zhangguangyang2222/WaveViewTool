/*****************************************************************************/
/**
* \file       imageprocess.h
* \author     Fanghua Guo
* \date       2024/08/21
* \version    TingSn3D V1.0
* \brief      图片处理头文件
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/
#ifndef IMAGE_PROCESS_H
#define IMAGE_PROCESS_H

#include "dll.h"

namespace ac {

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      把传入的矩形图片裁剪成带绿边的扇形图片
* \param[in]  srcImageFile    原始图片的全路径名
* \param[in]  dstImageFile    裁剪之后图片的全路径名
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void clipImageFanContour(const char *srcImageFile, const char *dstImageFile);



#ifdef __cplusplus
}
#endif

} // ac

#endif // IMAGE_PROCESS_H
