/*****************************************************************************/
/**
* \file       transformprocess.h
* \author     Fanghua Guo
* \date       2024/08/21
* \version    TingSn3D V1.0
* \brief      矩阵变换处理头文件
* \note       Copyright (c) 2020-2030  江苏霆升科技有限公司
* \remarks    修改日志
******************************************************************************/
#ifndef TRANSFORM_PROCESS_H
#define TRANSFORM_PROCESS_H

#include "dll.h"
#include <Eigen/Dense>
#include <vector>

namespace ac {


class DLL_API Transformer
{
public:

    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      输入NDI传入的坐标值和四元数，返回增广矩阵
    * \param[in]  position      NDI Transform的tx,ty,tz
    * \param[in]  quaternion    NDI Transform的q0, qx, qy, qz
    * \return     Eigen::Matrix4d 增广矩阵
    * \remarks    其它信息
    ******************************************************************************/
    static Eigen::Matrix4d quaternionToAugmentedMatrix(const double position[3], const double quaternion[4]);


    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      输入NDI传入的坐标值和四元数，返回增广矩阵，适用于经验模型
    * \param[in]  position      NDI Transform的tx,ty,tz
    * \param[in]  quaternion    NDI Transform的q0, qx, qy, qz
    * \return     Eigen::Matrix4d 增广矩阵
    * \remarks    其它信息
    ******************************************************************************/
    static Eigen::Matrix4d quaternionToExperienceModelArgumentedMatrix(const double position[3], const double quaternion[4]);


    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      将图像坐标转换为三维毫米单位
    * \param[in]  position      NDI Transform的tx,ty,tz
    * \param[in]  quaternion    NDI Transform的q0, qx, qy, qz
    * \return     Eigen::Vector3d 旋转平移变换矩阵
    * \remarks    其它信息
    ******************************************************************************/
    static Eigen::Vector3d getPointMatrix(const Eigen::Vector2d &point2D, const double position[3], const double quaternion[4]);


    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      按欧拉角排序，遇到奇异值时使用四元数排序
    * \param[in]  quaternions       原始的四元数数组
    * \param[out] sortedQuaternions 排序之后的四元数数组
    * \param[out] sortedIndices     排序之后的四元数索引数组
    * \return     void
    * \remarks    其它信息
    ******************************************************************************/
    static void sortQuaternions(const std::vector<Eigen::Quaterniond> &quaternions, std::vector<Eigen::Quaterniond> &sortedQuaternions, std::vector<int> &sortedIndices);



private:

    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      将图像上的点坐标转换为三维毫米坐标系
    * \param[in]  point2D         二维坐标
    * \return     Eigen::Vector3d 三维坐标
    * \remarks    其它信息
    ******************************************************************************/
    static Eigen::Vector3d pointsToMillimeter(const Eigen::Vector2d &point2D);


    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      返回按NDI Transform平移旋转后的点坐标
    * \param[in]  point         原始三维点坐标
    * \param[in]  position      NDI Transform的tx,ty,tz
    * \param[in]  quaternion    NDI Transform的q0, qx, qy, qz
    * \param[in]  center        三维中心点坐标
    * \return     Eigen::Vector3d 经旋转平移变换之后的点坐标
    * \remarks    其它信息
    ******************************************************************************/
    static Eigen::Vector3d rotateAndTranslate(const Eigen::Vector3d &point, const double position[3], const double quaternion[4], const Eigen::Vector3d &center = Eigen::Vector3d(0, 0, 0));


    /*****************************************************************************/
    /**
    * \author     xxx
    * \date       2024/08/22
    * \brief      按最大变化分量排序四元数
    * \param[in]  quaternions       原始的四元数数组
    * \param[out] sortedQuaternions 排序之后的四元数数组
    * \param[out] sortedIndices     排序之后的四元数索引数组
    * \return     void
    * \remarks    其它信息
    ******************************************************************************/
    static void sortQuaternionsByMaxVariation(const std::vector<Eigen::Quaterniond> &quaternions, std::vector<Eigen::Quaterniond> &sortedQuaternions, std::vector<int> &sortedIndices);

};


} // ac


#endif // TRANSFORM_PROCESS_H



