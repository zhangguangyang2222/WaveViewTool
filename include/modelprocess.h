/*****************************************************************************/
/**
* \file       modelprocess.h
* \author     Fanghua Guo
* \date       2024/08/21
* \version    TingSn3D V1.0
* \brief      模型处理头文件
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/
#ifndef MODEL_PROCESS_H
#define MODEL_PROCESS_H

#include "dll.h"

#include <vtkSmartPointer.h>
#include <vtkPolyData.h>
#include <vtkImageData.h>
#include <vtkTransform.h>
#include <Eigen/Dense>


namespace ac {

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      根据传入的pcd文件进行表面重建，生成ply文件（使用pcl进行表面重建）
* \param[in]  pcdFile    pcd文件的全路径名
* \param[in]  plyFile    ply文件的全路径名
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void createModelSurface(const char *pcdFile, const char *plyFile);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      根据传入的pcd文件进行表面重建，生成ply文件（使用cgal进行表面重建）
* \param[in]  pcdFile    pcd文件的全路径名
* \param[in]  plyFile    ply文件的全路径名
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void createModelSurface2(const char *pcdFile, const char *plyFile);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      把vtkPolyData的数据写入ply文件
* \param[in]  polyData   vtkPolyData的数据
* \param[in]  savePath   ply文件的全路径名
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void saveAsPlyFile(const vtkSmartPointer<vtkPolyData> &polyData, const char *savePath);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      读取ply/vtk/vtp/obj/stl/pcd格式的三维模型文件，数据保存到vtkPolyData中
* \param[in]  fileName   三维模型文件的全路径名
* \param[out] polyData   读取的模型数据
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void readModelFile(const char *fileName, vtkSmartPointer<vtkPolyData> &polyData);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      读取jpg/jpeg/png/bmp/tiff/tif格式的图片文件，数据保存到vtkImageData中
* \param[in]  fileName   三维模型文件的全路径名
* \param[out] imageData  读取的图片数据
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void readImageFile(const char *fileName, vtkSmartPointer<vtkImageData> &imageData);


/*****************************************************************************/
/**
* \author     Fanghua Guo
* \date       2024/08/22
* \brief      把Eigen的四维矩阵转换为vtk的变换矩阵
* \param[in]  matrix Eigen的四维矩阵
* \param[out] trans  vtk的变换矩阵
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void eigenMatrixToVtkTransform(const Eigen::Matrix4d &matrix, vtkSmartPointer<vtkTransform> &trans);


#ifdef __cplusplus
}
#endif

} // ac

#endif // MODEL_PROCESS_H
