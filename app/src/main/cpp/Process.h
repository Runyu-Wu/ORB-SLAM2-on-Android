/*
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 本软件为原创作品，未经授权不得转载或用于商业用途
 */
//
// Created by ys on 2017/6/20.
//

#ifndef SINGLEMARKER_PROCESS_H
#define SINGLEMARKER_PROCESS_H

#include "Frame.h"

class Process {
public:
    Process(Mat* _pImg){
        pImg = _pImg;
    }
    Mat* pImg;
    cv::Mat marker2origincamera;
    float matrix[16];
    bool Run();
    void DrawMarkers(vector<Marker> markers);
    void DrawSingleMarkers(Marker marker);
};


#endif //SINGLEMARKER_PROCESS_H
