/*
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 本软件为原创作品，未经授权不得转载或用于商业用途
 */

#ifndef GRID_MAP_GENERATOR_H
#define GRID_MAP_GENERATOR_H

#include <vector>
#include <opencv2/opencv.hpp>
#include "ORB/include/MapPoint.h"

/**
 * 2D栅格地图生成器
 * 将3D点云投影到2D平面，生成类似激光雷达的占据栅格地图
 */
class GridMapGenerator {
public:
    struct GridMapConfig {
        float resolution;        // 栅格分辨率 (米/格子)，例如 0.05 表示5cm一个格子
        float minHeight;         // 最小高度阈值 (米)，过滤地面以下的点
        float maxHeight;         // 最大高度阈值 (米)，过滤天花板以上的点
        int mapWidth;           // 地图宽度 (格子数)
        int mapHeight;          // 地图高度 (格子数)
        float originX;          // 地图原点X坐标 (米)
        float originZ;          // 地图原点Z坐标 (米)
        
        GridMapConfig() 
            : resolution(0.05f)    // 默认5cm分辨率
            , minHeight(-0.5f)     // 地面以下50cm
            , maxHeight(2.0f)      // 地面以上2m（人的高度范围）
            , mapWidth(400)        // 20m x 20m 的地图
            , mapHeight(400)
            , originX(-10.0f)      // 地图中心在原点
            , originZ(-10.0f)
        {}
    };
    
    GridMapGenerator(const GridMapConfig& config = GridMapConfig());
    
    /**
     * 从SLAM点云生成2D栅格地图
     * @param mapPoints SLAM地图点
     * @return 2D栅格地图 (0=未知, 127=空闲, 255=占据)
     */
    cv::Mat generateGridMap(const std::vector<ORB_SLAM2::MapPoint*>& mapPoints);
    
    /**
     * 生成彩色可视化地图
     * @param gridMap 输入的栅格地图
     * @return 彩色可视化图像 (黑色=占据, 白色=空闲, 灰色=未知)
     */
    cv::Mat visualizeGridMap(const cv::Mat& gridMap);
    
    /**
     * 将世界坐标转换为栅格坐标
     */
    bool worldToGrid(float worldX, float worldZ, int& gridX, int& gridY);
    
    /**
     * 将栅格坐标转换为世界坐标
     */
    void gridToWorld(int gridX, int gridY, float& worldX, float& worldZ);
    
    /**
     * 获取地图统计信息
     */
    struct MapStats {
        int totalCells;
        int occupiedCells;
        int freeCells;
        int unknownCells;
        float occupancyRate;
        float mapAreaM2;
    };
    MapStats getMapStats(const cv::Mat& gridMap);
    
    // 配置访问
    const GridMapConfig& getConfig() const { return config_; }
    void setConfig(const GridMapConfig& config) { config_ = config; }
    
private:
    GridMapConfig config_;
    
    // 内部辅助函数
    bool isValidGridCoord(int x, int y) const;
};

#endif // GRID_MAP_GENERATOR_H
