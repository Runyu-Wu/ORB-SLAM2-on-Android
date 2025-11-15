/*
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 本软件为原创作品，未经授权不得转载或用于商业用途
 */

#include <jni.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <android/log.h>
#include <vector>
#include <mutex>
#include <cmath>
#include <cfloat>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// 包含ORB-SLAM2相关头文件
#include "System.h"
#include "MapPoint.h"
#include "KeyFrame.h"

#define LOGI(...) ((void)__android_log_print(ANDROID_LOG_INFO, "PangolinViewer", __VA_ARGS__))
#define LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, "PangolinViewer", __VA_ARGS__))

// 全局变量
static ORB_SLAM2::System* g_pSLAM = nullptr;
static std::mutex g_viewerMutex;

// OpenGL ES shader sources
static const char* vertexShaderSource = R"(
attribute vec3 aPosition;
attribute vec3 aColor;
uniform mat4 uMVPMatrix;
uniform float uPointSize;
varying vec3 vColor;
void main() {
    gl_Position = uMVPMatrix * vec4(aPosition, 1.0);
    gl_PointSize = uPointSize;
    vColor = aColor;
}
)";

static const char* fragmentShaderSource = R"(
precision mediump float;
varying vec3 vColor;
varying float vDepth;
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

// OpenGL utilities
GLuint loadShader(GLenum shaderType, const char* source) {
    GLuint shader = glCreateShader(shaderType);
    if (shader != 0) {
        glShaderSource(shader, 1, &source, NULL);
        glCompileShader(shader);
        GLint compiled;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (!compiled) {
            GLint infoLen = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
            if (infoLen > 0) {
                char* infoLog = (char*)malloc(infoLen);
                glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
                LOGE("Error compiling shader: %s", infoLog);
                free(infoLog);
            }
            glDeleteShader(shader);
            shader = 0;
        }
    }
    return shader;
}

static GLuint gProgram;
static GLuint gvPositionHandle;
static GLuint gvColorHandle;
static GLuint guMVPMatrixHandle;
static GLuint guPointSizeHandle;

// 视角控制变量
static float g_cameraDistance = 3.0f;  // 更近的初始距离
static float g_cameraAngleX = 0.0f;    // 水平视角
static float g_cameraAngleY = 0.0f;    // 垂直视角
static float g_pointSize = 8.0f;

extern "C" {

JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeInitViewer(JNIEnv *env, jclass clazz) {
    LOGI("Initializing native 3D viewer");
    
    // Create shader program
    GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    
    gProgram = glCreateProgram();
    if (gProgram != 0) {
        glAttachShader(gProgram, vertexShader);
        glAttachShader(gProgram, fragmentShader);
        glLinkProgram(gProgram);
        
        GLint linkStatus;
        glGetProgramiv(gProgram, GL_LINK_STATUS, &linkStatus);
        if (linkStatus != GL_TRUE) {
            GLint bufLength = 0;
            glGetProgramiv(gProgram, GL_INFO_LOG_LENGTH, &bufLength);
            if (bufLength > 0) {
                char* buf = (char*)malloc(bufLength);
                glGetProgramInfoLog(gProgram, bufLength, NULL, buf);
                LOGE("Error linking program: %s", buf);
                free(buf);
            }
            glDeleteProgram(gProgram);
            gProgram = 0;
        }
    }
    
    if (gProgram != 0) {
        gvPositionHandle = glGetAttribLocation(gProgram, "aPosition");
        gvColorHandle = glGetAttribLocation(gProgram, "aColor");
        guMVPMatrixHandle = glGetUniformLocation(gProgram, "uMVPMatrix");
        guPointSizeHandle = glGetUniformLocation(gProgram, "uPointSize");
        
        // 启用深度测试
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        
        // 设置背景颜色为深蓝色而不是黑色
        glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
        
        // OpenGL ES 2.0 不支持 GL_PROGRAM_POINT_SIZE，改用着色器内控制
        // glEnable(GL_PROGRAM_POINT_SIZE);
        
        LOGI("Shader program initialized successfully");
    } else {
        LOGE("Failed to create shader program");
    }
}

JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRenderFrame(JNIEnv *env, jclass clazz) {
    LOGI("3D render frame called - SLAM system: %p", g_pSLAM);
    
    if (gProgram == 0) {
        LOGE("Shader program not initialized!");
        return;
    }
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    // 清除缓冲区
    glClearColor(0.0f, 0.0f, 0.3f, 1.0f);  // 深蓝色背景便于对比
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // 暂时禁用深度测试，确保所有点都可见
    glDisable(GL_DEPTH_TEST);
    
    glUseProgram(gProgram);
    
    // 创建透视投影矩阵和视图矩阵
    float viewMatrix[16];
    float projMatrix[16];
    float mvpMatrix[16];
    
    // 设置视图矩阵 (相机位置)
    float cameraX = g_cameraDistance * sin(g_cameraAngleY) * cos(g_cameraAngleX);
    float cameraY = g_cameraDistance * sin(g_cameraAngleX);
    float cameraZ = g_cameraDistance * cos(g_cameraAngleY) * cos(g_cameraAngleX);
    
    // 简单的视图矩阵 (look at origin)
    float length = sqrt(cameraX*cameraX + cameraY*cameraY + cameraZ*cameraZ);
    viewMatrix[0] = 1.0f; viewMatrix[1] = 0.0f; viewMatrix[2] = 0.0f; viewMatrix[3] = -cameraX;
    viewMatrix[4] = 0.0f; viewMatrix[5] = 1.0f; viewMatrix[6] = 0.0f; viewMatrix[7] = -cameraY;
    viewMatrix[8] = 0.0f; viewMatrix[9] = 0.0f; viewMatrix[10] = 1.0f; viewMatrix[11] = -cameraZ;
    viewMatrix[12] = 0.0f; viewMatrix[13] = 0.0f; viewMatrix[14] = 0.0f; viewMatrix[15] = 1.0f;
    
    // 透视投影矩阵
    float fov = 90.0f * M_PI / 180.0f;  // 更大的视野角度
    float aspect = 1.0f;
    float near = 0.001f;  // 更近的近裁剪平面
    float far = 50.0f;   // 更远的远裁剪平面
    float f = 1.0f / tan(fov / 2.0f);
    
    projMatrix[0] = f/aspect; projMatrix[1] = 0.0f; projMatrix[2] = 0.0f; projMatrix[3] = 0.0f;
    projMatrix[4] = 0.0f; projMatrix[5] = f; projMatrix[6] = 0.0f; projMatrix[7] = 0.0f;
    projMatrix[8] = 0.0f; projMatrix[9] = 0.0f; projMatrix[10] = -(far+near)/(far-near); projMatrix[11] = -2.0f*far*near/(far-near);
    projMatrix[12] = 0.0f; projMatrix[13] = 0.0f; projMatrix[14] = -1.0f; projMatrix[15] = 0.0f;
    
    // 组合MVP矩阵 (这里简化为只使用透视投影)
    for(int i = 0; i < 16; i++) {
        mvpMatrix[i] = projMatrix[i];
    }
    
    glUniformMatrix4fv(guMVPMatrixHandle, 1, GL_FALSE, mvpMatrix);
    glUniform1f(guPointSizeHandle, 30.0f); // 巨大的点便于观察
    
    // 检查OpenGL错误
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOGE("OpenGL error before rendering: %d", error);
    }
    
    // 获取并渲染地图点
    if (!g_pSLAM) {
        LOGE("SLAM system pointer is null!");
        return;
    }
    
    if (!g_pSLAM->mpTracker) {
        LOGE("SLAM tracker is null!");
        return;
    }
    
    if (!g_pSLAM->mpTracker->mpMap) {
        LOGE("SLAM map is null!");
        return;
    }
    
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->mpTracker->mpMap->GetAllMapPoints();
    LOGI("Total map points available: %d", (int)vpMPs.size());
    
    if (!vpMPs.empty()) {
        std::vector<float> vertices;
        std::vector<float> colors;
        
        // 第一遍：分析坐标范围
        float minX = FLT_MAX, maxX = -FLT_MAX;
        float minY = FLT_MAX, maxY = -FLT_MAX;
        float minZ = FLT_MAX, maxZ = -FLT_MAX;
        
        std::vector<cv::Point3f> worldPoints;
        for (size_t i = 0; i < vpMPs.size(); i++) {
            if (vpMPs[i] && !vpMPs[i]->isBad()) {
                cv::Mat pos = vpMPs[i]->GetWorldPos();
                if (!pos.empty() && pos.rows >= 3) {
                    float x = pos.at<float>(0);
                    float y = pos.at<float>(1);
                    float z = pos.at<float>(2);
                    
                    worldPoints.push_back(cv::Point3f(x, y, z));
                    
                    minX = std::min(minX, x); maxX = std::max(maxX, x);
                    minY = std::min(minY, y); maxY = std::max(maxY, y);
                    minZ = std::min(minZ, z); maxZ = std::max(maxZ, z);
                }
            }
        }
        
        LOGI("Point cloud range: X[%.3f, %.3f], Y[%.3f, %.3f], Z[%.3f, %.3f]", 
             minX, maxX, minY, maxY, minZ, maxZ);
        
        // 计算中心点和缩放因子
        float centerX = (minX + maxX) * 0.5f;
        float centerY = (minY + maxY) * 0.5f;
        float centerZ = (minZ + maxZ) * 0.5f;
        
        float rangeX = maxX - minX;
        float rangeY = maxY - minY;
        float rangeZ = maxZ - minZ;
        float maxRange = std::max({rangeX, rangeY, rangeZ});
        
        // 归一化到[-1, 1]范围
        float scale = maxRange > 0 ? 2.0f / maxRange : 1.0f;
        
        LOGI("Normalization: center(%.3f, %.3f, %.3f), scale=%.3f", 
             centerX, centerY, centerZ, scale);
        
        // 第二遍：归一化坐标并添加到渲染列表
        for (const auto& point : worldPoints) {
            // 归一化坐标
            float x = (point.x - centerX) * scale;
            float y = (point.y - centerY) * scale;
            float z = (point.z - centerZ) * scale;
            
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
            
            // 根据深度设置颜色
            float depth = (z + 1.0f) * 0.5f; // 映射到[0,1]
            colors.push_back(1.0f - depth);  // R: 远处红色
            colors.push_back(depth);         // G: 近处绿色  
            colors.push_back(0.5f);          // B: 固定蓝色分量
        }
        
        LOGI("Valid map points to render: %d", (int)(vertices.size() / 3));
        
        if (!vertices.empty()) {
            // 启用顶点属性数组
            glEnableVertexAttribArray(gvPositionHandle);
            glEnableVertexAttribArray(gvColorHandle);
            
            // 设置顶点数据
            glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertices.data());
            glVertexAttribPointer(gvColorHandle, 3, GL_FLOAT, GL_FALSE, 0, colors.data());
            
            // 绘制点
            glDrawArrays(GL_POINTS, 0, vertices.size() / 3);
            
            // 检查OpenGL错误
            error = glGetError();
            if (error != GL_NO_ERROR) {
                LOGE("OpenGL error after drawing: %d", error);
            }
            
            // 禁用顶点属性数组
            glDisableVertexAttribArray(gvPositionHandle);
            glDisableVertexAttribArray(gvColorHandle);
            
            LOGI("Successfully rendered %d map points", (int)(vertices.size() / 3));
        } else {
            LOGE("No valid vertices to render!");
        }
    } else {
        LOGE("No map points available!");
        
        // 渲染一些测试点以确保OpenGL工作正常
        std::vector<float> testVertices = {
            // 前景大点
            0.0f, 0.0f, -0.5f,   // 中心红点
            0.5f, 0.0f, -0.5f,   // 右侧绿点
            -0.5f, 0.0f, -0.5f,  // 左侧蓝点
            0.0f, 0.5f, -0.5f,   // 上侧黄点
            0.0f, -0.5f, -0.5f,  // 下侧紫点
            // 远景小点
            0.0f, 0.0f, 0.5f,    // 远中心青点
        };
        std::vector<float> testColors = {
            1.0f, 0.0f, 0.0f,    // 红色
            0.0f, 1.0f, 0.0f,    // 绿色
            0.0f, 0.0f, 1.0f,    // 蓝色
            1.0f, 1.0f, 0.0f,    // 黄色
            1.0f, 0.0f, 1.0f,    // 紫色
            0.0f, 1.0f, 1.0f     // 青色
        };
        
        glEnableVertexAttribArray(gvPositionHandle);
        glEnableVertexAttribArray(gvColorHandle);
        
        glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, testVertices.data());
        glVertexAttribPointer(gvColorHandle, 3, GL_FLOAT, GL_FALSE, 0, testColors.data());
        
        glDrawArrays(GL_POINTS, 0, 6); // 渲染6个测试点
        
        glDisableVertexAttribArray(gvPositionHandle);
        glDisableVertexAttribArray(gvColorHandle);
        
        LOGI("Rendered 6 test points due to no SLAM data");
    }
}

JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetViewport(JNIEnv *env, jclass clazz,
                                                                   jint width, jint height) {
    LOGI("Setting viewport: %d x %d", width, height);
    glViewport(0, 0, width, height);
}

// 设置SLAM系统引用的函数
JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetSLAMSystem(JNIEnv *env, jclass clazz, 
                                                                      jlong slamPtr) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_pSLAM = reinterpret_cast<ORB_SLAM2::System*>(slamPtr);
    LOGI("SLAM system set for 3D visualization: %p (ptr=%ld)", g_pSLAM, slamPtr);
    
    if (g_pSLAM) {
        LOGI("SLAM system successfully set and is valid");
    } else {
        LOGE("SLAM system pointer is null!");
    }
}

// 触摸控制函数 - 用于旋转视角
JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnTouch(JNIEnv *env, jclass clazz,
                                                               jfloat deltaX, jfloat deltaY) {
    // 触摸灵敏度
    const float sensitivity = 0.01f;
    
    // 更新相机角度
    g_cameraAngleY += deltaX * sensitivity;
    g_cameraAngleX += deltaY * sensitivity;
    
    // 限制X轴角度范围
    const float maxAngleX = M_PI * 0.4f; // 约72度
    if (g_cameraAngleX > maxAngleX) g_cameraAngleX = maxAngleX;
    if (g_cameraAngleX < -maxAngleX) g_cameraAngleX = -maxAngleX;
    
    LOGI("Camera angles: X=%.3f, Y=%.3f", g_cameraAngleX, g_cameraAngleY);
}

// 缩放控制函数
JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnScale(JNIEnv *env, jclass clazz,
                                                                jfloat scaleFactor) {
    // 更新相机距离
    g_cameraDistance /= scaleFactor;
    
    // 限制缩放范围
    const float minDistance = 1.0f;
    const float maxDistance = 50.0f;
    if (g_cameraDistance < minDistance) g_cameraDistance = minDistance;
    if (g_cameraDistance > maxDistance) g_cameraDistance = maxDistance;
    
    LOGI("Camera distance: %.3f", g_cameraDistance);
}

// 重置视角函数
JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeResetView(JNIEnv *env, jclass clazz) {
    g_cameraDistance = 5.0f;
    g_cameraAngleX = 0.3f;
    g_cameraAngleY = 0.5f;
    LOGI("View reset to default");
}

} // extern "C"