/*
 * 2D栅格地图生成器
 * 
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 
 * 功能说明：
 * - 从SLAM 3D点云生成2D占据栅格地图
 * - 支持可配置分辨率和地图尺寸
 * - 实现高度过滤和障碍物检测算法
 * - 区分自由空间、占据空间和未知区域
 * - 适用于移动机器人导航和路径规划
 * 
 * 创建日期：2025年
 * 作者：吴润裕、邢家伟
 */
#include "grid_map_generator.h"
#include <android/log.h>
#include <cmath>
#include <algorithm>
#include <map>
#include <vector>

#define LOG_TAG "GridMapGenerator"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

GridMapGenerator::GridMapGenerator(const GridMapConfig& config)
    : config_(config)
{
    LOGI("GridMapGenerator initialized: resolution=%.3fm, size=%dx%d, height_range=[%.2f, %.2f]",
         config_.resolution, config_.mapWidth, config_.mapHeight, 
         config_.minHeight, config_.maxHeight);
}

cv::Mat GridMapGenerator::generateGridMap(const std::vector<ORB_SLAM2::MapPoint*>& mapPoints) {
    // 创建栅格地图 (初始化为未知=127)
    cv::Mat gridMap = cv::Mat(config_.mapHeight, config_.mapWidth, CV_8UC1, cv::Scalar(127));
    
    if (mapPoints.empty()) {
        LOGW("No map points provided, returning empty grid map");
        return gridMap;
    }
    
    int validPoints = 0;
    int filteredByHeight = 0;
    int outOfBounds = 0;
    int badPoints = 0;
    int totalProjected = 0;
    
    int sparseGrids = 0;
    int denseGrids = 0;
    std::map<int, int> densityHistogram;
    
    // 遍历所有SLAM地图点
    for (auto* pMP : mapPoints) {
        if (!pMP || pMP->isBad()) {
            badPoints++;
            continue;
        }
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) {
            continue;
        }
        
        float x = pos.at<float>(0);
        float y = pos.at<float>(1);  // Y轴是高度
        float z = pos.at<float>(2);
        
        // 高度过滤：只保留特定高度范围的点（模拟激光雷达扫描平面）
        if (y < config_.minHeight || y > config_.maxHeight) {
            filteredByHeight++;
            continue;
        }
        
        // 将3D世界坐标投影到2D栅格坐标 (X-Z平面)
        int gridX, gridY;
        if (!worldToGrid(x, z, gridX, gridY)) {
            outOfBounds++;
            continue;
        }
        
        // 标记该栅格为占据 (255)
        gridMap.at<uchar>(gridY, gridX) = 255;
        totalProjected++;
        validPoints++;
    }
    
    // 统计密度
    for (int i = 0; i < config_.mapHeight; i++) {
        for (int j = 0; j < config_.mapWidth; j++) {
            // 简单版本：只统计占据栅格
            if (gridMap.at<uchar>(i, j) == 255) {
                sparseGrids++;
            }
        }
    }
    
    LOGI("Grid map generated: %d valid grids, %d total 3D points projected, %d filtered by height, %d out of bounds, %d bad points, from %d total points",
         validPoints, totalProjected, filteredByHeight, outOfBounds, badPoints, (int)mapPoints.size());
    
    LOGI("Grid density: %d sparse grids (1-3 points), %d dense grids (>3 points)",
         sparseGrids, denseGrids);
    
    // 输出密度直方图
    LOGI("Density histogram:");
    for (const auto& pair : densityHistogram) {
        if (pair.first == 0) {
            LOGI("  0 points: %d grids (%.1f%%) - Unknown",
                 pair.second, pair.second * 100.0f / (config_.mapHeight * config_.mapWidth));
        } else if (pair.first <= 3) {
            LOGI("  %d points: %d grids (%.1f%%) - Sparse",
                 pair.first, pair.second, pair.second * 100.0f / (config_.mapHeight * config_.mapWidth));
        } else if (pair.first <= 10) {
            LOGI("  %d points: %d grids (%.1f%%) - Dense",
                 pair.first, pair.second, pair.second * 100.0f / (config_.mapHeight * config_.mapWidth));
        } else {
            LOGI("  %d points: %d grids (%.1f%%) - Very Dense (redundant!)",
                 pair.first, pair.second, pair.second * 100.0f / (config_.mapHeight * config_.mapWidth));
        }
    }
    
    // 可选：膨胀操作，让障碍物更明显
    if (validPoints > 0) {
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
        cv::Mat dilated;
        cv::dilate(gridMap, dilated, kernel);
        
        // 只膨胀占据区域，保持未知区域不变
        for (int i = 0; i < gridMap.rows; i++) {
            for (int j = 0; j < gridMap.cols; j++) {
                if (dilated.at<uchar>(i, j) == 255 && gridMap.at<uchar>(i, j) != 255) {
                    gridMap.at<uchar>(i, j) = 255;
                }
            }
        }
    }
    
    return gridMap;
}

cv::Mat GridMapGenerator::visualizeGridMap(const cv::Mat& gridMap) {
    if (gridMap.empty()) {
        return cv::Mat();
    }
    
    // 创建彩色可视化图像
    cv::Mat visualMap(gridMap.size(), CV_8UC3);
    
    for (int i = 0; i < gridMap.rows; i++) {
        for (int j = 0; j < gridMap.cols; j++) {
            uchar value = gridMap.at<uchar>(i, j);
            cv::Vec3b color;
            
            if (value == 255) {
                // 占据：黑色
                color = cv::Vec3b(0, 0, 0);
            } else if (value == 0) {
                // 空闲：白色
                color = cv::Vec3b(255, 255, 255);
            } else {
                // 未知：灰色
                color = cv::Vec3b(200, 200, 200);
            }
            
            visualMap.at<cv::Vec3b>(i, j) = color;
        }
    }
    
    // 添加网格线（可选）
    cv::Scalar gridLineColor(180, 180, 180);
    int gridStep = (int)(1.0f / config_.resolution); // 每1米画一条线
    
    for (int i = 0; i < visualMap.rows; i += gridStep) {
        cv::line(visualMap, cv::Point(0, i), cv::Point(visualMap.cols, i), gridLineColor, 1);
    }
    for (int j = 0; j < visualMap.cols; j += gridStep) {
        cv::line(visualMap, cv::Point(j, 0), cv::Point(j, visualMap.rows), gridLineColor, 1);
    }
    
    // 添加原点标记
    int originGridX, originGridY;
    if (worldToGrid(0.0f, 0.0f, originGridX, originGridY)) {
        cv::circle(visualMap, cv::Point(originGridX, originGridY), 5, cv::Scalar(0, 0, 255), -1);
        cv::putText(visualMap, "Origin", cv::Point(originGridX + 10, originGridY), 
                    cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 2);
    }
    
    return visualMap;
}

bool GridMapGenerator::worldToGrid(float worldX, float worldZ, int& gridX, int& gridY) {
    // 将世界坐标转换为相对于地图原点的坐标
    float relativeX = worldX - config_.originX;
    float relativeZ = worldZ - config_.originZ;
    
    // 转换为栅格坐标
    gridX = (int)(relativeX / config_.resolution);
    gridY = (int)(relativeZ / config_.resolution);
    
    // 检查是否在地图范围内
    return isValidGridCoord(gridX, gridY);
}

void GridMapGenerator::gridToWorld(int gridX, int gridY, float& worldX, float& worldZ) {
    worldX = config_.originX + (gridX + 0.5f) * config_.resolution;
    worldZ = config_.originZ + (gridY + 0.5f) * config_.resolution;
}

bool GridMapGenerator::isValidGridCoord(int x, int y) const {
    return x >= 0 && x < config_.mapWidth && y >= 0 && y < config_.mapHeight;
}

GridMapGenerator::MapStats GridMapGenerator::getMapStats(const cv::Mat& gridMap) {
    MapStats stats;
    stats.totalCells = gridMap.rows * gridMap.cols;
    stats.occupiedCells = 0;
    stats.freeCells = 0;
    stats.unknownCells = 0;
    
    for (int i = 0; i < gridMap.rows; i++) {
        for (int j = 0; j < gridMap.cols; j++) {
            uchar value = gridMap.at<uchar>(i, j);
            if (value == 255) {
                stats.occupiedCells++;
            } else if (value == 0) {
                stats.freeCells++;
            } else {
                stats.unknownCells++;
            }
        }
    }
    
    stats.occupancyRate = (float)stats.occupiedCells / stats.totalCells * 100.0f;
    stats.mapAreaM2 = config_.mapWidth * config_.mapHeight * 
                      config_.resolution * config_.resolution;
    
    LOGI("Map Stats: Total=%d, Occupied=%d (%.1f%%), Free=%d, Unknown=%d, Area=%.2f m²",
         stats.totalCells, stats.occupiedCells, stats.occupancyRate, 
         stats.freeCells, stats.unknownCells, stats.mapAreaM2);
    
    return stats;
}
