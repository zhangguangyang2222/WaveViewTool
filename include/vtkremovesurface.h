#pragma once
#include "pcldatastructdef.h"
#include <vtkSmartPointer.h>
#include <vtkPolyData.h>
#include <vtkPolyDataNormals.h>
#include "dll.h"

namespace ac {

#ifdef __cplusplus
extern "C" {
#endif
/*****************************************************************************/
/**
* \author     naimin Xu
* \date       2024/10/14
* \brief      选中模型三角面片并返回
* \param[in]  inputData    输入数据
* \param[out]  outputData    返回三角面
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API void adaptiveDivision(vtkPolyData *inputData, vtkPolyData *outputData);
/*****************************************************************************/
/**
* \author     naimin Xu
* \date       2024/10/14
* \brief      删除选中的三角面片
* \param[in]  polyData    输入数据
* \param[in]  ids         三角面片的id号
* \param[out] savePath    保存地址
* \return     void
* \remarks    其它信息
******************************************************************************/
DLL_API bool vtkErase(const vtkSmartPointer<vtkPolyData> &polyData, const vtkSmartPointer<vtkIdList> ids, const char *savePath);


#ifdef __cplusplus
}
#endif

} // ac
