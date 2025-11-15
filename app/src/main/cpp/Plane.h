/*
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 本软件为原创作品，未经授权不得转载或用于商业用途
 */
//
// Created by ys on 2017/6/20.
//

#ifndef ORB_SLAM2_ANDROID_PLANE_H
#define ORBTEST_PLANE_H
#include "System.h"

class Plane {
public:
    Plane(){}
    cv::Mat DetectPlane(const cv::Mat Tcw, const std::vector<ORB_SLAM2::MapPoint*> &vMPs, const int iterations);
    void Recompute();

    //normal
    cv::Mat n;
    //origin
    cv::Mat o;
    //arbitrary orientation along normal
    float rang;
    //transformation from world to the plane
    cv::Mat Tpw;
    //MapPoints that define the plane
    std::vector<ORB_SLAM2::MapPoint*> mvMPs;
    //camera pose when the plane was first observed (to compute normal direction)
    cv::Mat mTcw, XC;
};


#endif //ORBTEST_PLANE_H
