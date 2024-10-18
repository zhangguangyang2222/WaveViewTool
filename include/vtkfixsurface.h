#pragma once

#include"dll.h"

#include<iostream>
#include<pcl/common/common.h>
#include<pcl/point_types.h>
#include<pcl/point_cloud.h>
#include<pcl/search/kdtree.h>
#include<pcl/common/transforms.h>
#include<pcl/filters/voxel_grid.h>
#include<pcl/io/pcd_io.h>
#include<fstream>
#include<vector>
#include<opencv2/opencv.hpp>

// vtk
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkPicker.h>
#include <vtkPointPicker.h>
#include <vtkPropPicker.h>
#include <vtkKdTreePointLocator.h>
#include <vtkObjectFactory.h>
#include <vtkPolyDataMapper.h>
#include <vtkExtractGeometry.h>
#include <set>
#include <vtkSTLReader.h>
#include <vtkNew.h>
#include <vtkProperty.h>

using namespace std;
using namespace cv;

const float m_radius = 0.0000001;

namespace ac {
#ifdef __cplusplus
    extern "C" {
#endif
    class DLL_API Fix
    {
        // 三角面片结构体，包含三个顶点在顶点数据中的索引
        struct TRI
        {
            int m_index1;
            int m_index2;
            int m_index3;
        };

        // 三角形边结构体，包含两个顶点在顶点数据中的索引
        struct EDGE
        {
            int m_index1;
            int m_index2;
            bool m_deal = false;
        };

        struct close_Point
        {
            float d = 0.;
            pcl::PointXYZ p;
            int index = 0;
        };

        struct VERTEX
        {
            pcl::PointXYZ p1;
            pcl::PointXYZ p2;
            pcl::PointXYZ p3;
        };

    private:
        static bool cmpD(close_Point p1, close_Point p2); // 自定义排序
        bool calPlaneNormal(pcl::PointCloud<pcl::PointXYZ>::Ptr input_cloud, vector<float> &output); // 计算平面法向量
        void saveBinStl(pcl::PointCloud<pcl::PointXYZ>::Ptr input_cloud, pcl::PointXYZ input_centroid); // 保存中间文件
        void saveBinStl(vector<VERTEX> &input_cols, const string &output_path);
        void removeDuplicates(pcl::PointCloud<pcl::PointXYZ>::Ptr input_cloud, pcl::PointCloud<pcl::PointXYZ>::Ptr output_cloud); // 移除重复点
        bool proPoint2Xoy(vector<float> &input_normal, pcl::PointCloud<pcl::PointXYZ>::Ptr input_cloud, pcl::PointCloud<pcl::PointXYZ>::Ptr pro_cloud, Eigen::Matrix3f &output_transform); // 点云投影
        int rayCloud(pcl::PointXYZI input_cloud, pcl::PointCloud<pcl::PointXYZ>::Ptr ctr_cloud); // 射线法确定位于多边形内部的点
        int creatNewTri(pcl::PointXYZ seed_point, pcl::PointCloud<pcl::PointXYZI>::Ptr tar_cloud, bool iscen, int cur_index, bool isfirst, pcl::search::KdTree<pcl::PointXYZ>::Ptr input_kd); // 空洞修补
        bool saveBinStl(const char *output_path); // 保存修补模型
        bool saveBinStlCurTris(vector<TRI> &input_tris, pcl::PointCloud<pcl::PointXYZ>::Ptr vertexPoinds, const string output_path); // 保存当前输入三角面片信息
        void extractBoardCloud(); // 提取边界点
        void orderBoardCloud(); // 边界点排序
        void proToXoyPlane(); // 点云投影
        void extractBoardMidCloud(); // 提取边界中心点
        bool isCrossed(pcl::PointXYZI p1, pcl::PointXYZI p2, pcl::PointXYZI p3, pcl::PointXYZI p4); // 判断两直线是否相交
        bool isRepeated(pcl::PointXYZI p1, pcl::PointXYZI p2); // 判断两点是否重合
        void createEdgeKdTree(pcl::PointCloud<pcl::PointXYZI>::Ptr input_data, pcl::search::KdTree<pcl::PointXYZ>::Ptr out_tree); // 创建边中点kd_tree
        bool preData(const vtkSmartPointer<vtkPolyData> &polyData, const vtkSmartPointer<vtkIdList> ids); // 从输入数据中提取所需要的信息
        bool runPro(const char *savePath); // 核心执行函数

    public:
        bool eraseFixModel(const vtkSmartPointer<vtkPolyData> &polyData, const vtkSmartPointer<vtkIdList> ids, const char *savePath);

    private:
        vector<VERTEX> m_vertexCols; // 输入三角形对应的顶点集合
        vector<TRI> m_tris; // 框选三角面片集合
        vector<EDGE> m_edges; // 三角面片对应的边集合
        vector<TRI> m_new_tris; // 新建三角形集合
        vector<EDGE> m_board_edges; // 边界边集合
        pcl::PointXYZI m_mid_point1, m_mid_point2, m_mid_point3; // 边界中点临时变量
        vector<int> m_point_index; // kd_tree相关参数集合
        vector<float> m_point_d;
        pcl::PointXYZ m_centroid_point; // 框选三角面片重心
        pcl::PointXYZ m_pro_centroid_point;
        Eigen::Matrix3f m_ro_matrix; // 平面->xoy平面投影变换     

        pcl::PointCloud<pcl::PointXYZ>::Ptr m_selectedCloud = nullptr;
        pcl::PointCloud<pcl::PointXYZI>::Ptr m_midClouds = nullptr;
        pcl::PointCloud<pcl::PointXYZ>::Ptr m_xoyCloud = nullptr;
        pcl::PointCloud<pcl::PointXYZ>::Ptr m_copyAfterOrder = nullptr;
        pcl::PointCloud<pcl::PointXYZ>::Ptr m_afterOrderCloud = nullptr;
        pcl::PointCloud<pcl::PointXYZI>::Ptr m_boardCloud = nullptr;
        pcl::PointCloud<pcl::PointXYZ>::Ptr m_midCloudOfXoy = nullptr; // xoy上边界边中点
        pcl::PointCloud<pcl::PointXYZI>::Ptr m_tarCloud = nullptr; // 递归函数输入的目标点云

        pcl::search::KdTree<pcl::PointXYZ>::Ptr m_treeXoy = nullptr;
        pcl::search::KdTree<pcl::PointXYZI>::Ptr m_treeEdge = nullptr;
        pcl::search::KdTree<pcl::PointXYZI>::Ptr m_treeBoard = nullptr;

    };
#ifdef __cplusplus
    }
#endif

}



