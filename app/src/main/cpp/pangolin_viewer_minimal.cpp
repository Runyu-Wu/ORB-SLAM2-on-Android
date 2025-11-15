/*
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 本软件为原创作品，未经授权不得转载或用于商业用途
 */

#include <jni.h>
#include <android/log.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <vector>
#include <algorithm>

// 包含ORB-SLAM2相关头文件
#include "System.h"
#include "MapPoint.h"
#include "KeyFrame.h"

#define LOGI(...) ((void)__android_log_print(ANDROID_LOG_INFO, "PointCloudViewer", __VA_ARGS__))
#define LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, "PointCloudViewer", __VA_ARGS__))

// 全局变量
static ORB_SLAM2::System* g_pSLAM = nullptr;
static std::mutex g_viewerMutex;
static float g_cameraDistance = 3.0f;
static float g_cameraAngleX = 0.0f;
static float g_cameraAngleY = 0.0f;
static int g_surfaceWidth = 1;
static int g_surfaceHeight = 1;

// OpenGL ES shader sources for 3D point cloud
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
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

// OpenGL handles
static GLuint gProgram = 0;
static GLuint gPositionHandle = 0;
static GLuint gColorHandle = 0;
static GLuint gPointSizeHandle = 0;
static GLuint gMVPMatrixHandle = 0;

static GLuint loadShader(GLenum shaderType, const char* shaderSource) {
    GLuint shader = glCreateShader(shaderType);
    if (shader) {
        glShaderSource(shader, 1, &shaderSource, NULL);
        glCompileShader(shader);
        GLint compiled = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (!compiled) {
            GLint infoLen = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
            if (infoLen) {
                char* buf = (char*) malloc(infoLen);
                if (buf) {
                    glGetShaderInfoLog(shader, infoLen, NULL, buf);
                    LOGE("Could not compile shader %d:\n%s\n", shaderType, buf);
                    free(buf);
                }
            }
            glDeleteShader(shader);
            shader = 0;
        }
    }
    return shader;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeInitViewer(JNIEnv *env, jclass clazz) {
    LOGI("=== INITIALIZING TEST POINT VIEWER ===");
    
    try {
        // 加载顶点着色器
        GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexShaderSource);
        if (!vertexShader) {
            LOGE("Failed to load vertex shader");
            return;
        }

        // 加载片段着色器
        GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
        if (!fragmentShader) {
            LOGE("Failed to load fragment shader");
            return;
        }

        // 创建着色器程序
        gProgram = glCreateProgram();
        if (gProgram) {
            glAttachShader(gProgram, vertexShader);
            glAttachShader(gProgram, fragmentShader);
            glLinkProgram(gProgram);
            
            GLint linkStatus = GL_FALSE;
            glGetProgramiv(gProgram, GL_LINK_STATUS, &linkStatus);
            if (linkStatus != GL_TRUE) {
                GLint bufLength = 0;
                glGetProgramiv(gProgram, GL_INFO_LOG_LENGTH, &bufLength);
                if (bufLength) {
                    char* buf = (char*) malloc(bufLength);
                    if (buf) {
                        glGetProgramInfoLog(gProgram, bufLength, NULL, buf);
                        LOGE("Could not link program:\n%s\n", buf);
                        free(buf);
                    }
                }
                glDeleteProgram(gProgram);
                gProgram = 0;
                return;
            }
            
            // 获取着色器变量的句柄
            gPositionHandle = glGetAttribLocation(gProgram, "aPosition");
            gColorHandle = glGetAttribLocation(gProgram, "aColor");
            gPointSizeHandle = glGetUniformLocation(gProgram, "uPointSize");
            gMVPMatrixHandle = glGetUniformLocation(gProgram, "uMVPMatrix");
            
            LOGI("3D Shader program created successfully!");
            LOGI("Handles - Position: %d, Color: %d, PointSize: %d, MVP: %d", 
                 gPositionHandle, gColorHandle, gPointSizeHandle, gMVPMatrixHandle);
            
            // 启用混合
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
        } else {
            LOGE("Failed to create shader program");
        }
    } catch (...) {
        LOGE("Exception during OpenGL initialization");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRenderFrame(JNIEnv *env, jclass clazz) {
    LOGI("=== 3D RENDER FRAME CALLED ===");
    
    if (gProgram == 0) {
        LOGE("Shader program not initialized!");
        return;
    }
    
    try {
        std::lock_guard<std::mutex> lock(g_viewerMutex);
        
        // 清除屏幕为深蓝色
        glClearColor(0.05f, 0.05f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // 启用深度测试用于3D效果
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        
        // 使用着色器程序
        glUseProgram(gProgram);
        
        // 创建3D透视投影矩阵
        float viewMatrix[16];
        float projMatrix[16];
        float mvpMatrix[16];
        
        // 设置相机位置（球坐标系）
        float cameraX = g_cameraDistance * sin(g_cameraAngleY) * cos(g_cameraAngleX);
        float cameraY = g_cameraDistance * sin(g_cameraAngleX);
        float cameraZ = g_cameraDistance * cos(g_cameraAngleY) * cos(g_cameraAngleX);
        
        // 透视投影矩阵
        float fov = 45.0f * M_PI / 180.0f;  // 适中的视野角度
        float aspect = (float)g_surfaceWidth / (float)g_surfaceHeight;
        float near = 0.1f;
        float far = 100.0f;
        float f = 1.0f / tan(fov / 2.0f);
        
        projMatrix[0] = f/aspect; projMatrix[1] = 0.0f; projMatrix[2] = 0.0f; projMatrix[3] = 0.0f;
        projMatrix[4] = 0.0f; projMatrix[5] = f; projMatrix[6] = 0.0f; projMatrix[7] = 0.0f;
        projMatrix[8] = 0.0f; projMatrix[9] = 0.0f; projMatrix[10] = -(far+near)/(far-near); projMatrix[11] = -2.0f*far*near/(far-near);
        projMatrix[12] = 0.0f; projMatrix[13] = 0.0f; projMatrix[14] = -1.0f; projMatrix[15] = 0.0f;
        
        // 视图矩阵（lookAt原点）
        float length = sqrt(cameraX*cameraX + cameraY*cameraY + cameraZ*cameraZ);
        if (length > 0) {
            cameraX /= length; cameraY /= length; cameraZ /= length;
        }
        
        // 简化的视图矩阵
        viewMatrix[0] = 1.0f; viewMatrix[1] = 0.0f; viewMatrix[2] = 0.0f; viewMatrix[3] = -g_cameraDistance * cameraX;
        viewMatrix[4] = 0.0f; viewMatrix[5] = 1.0f; viewMatrix[6] = 0.0f; viewMatrix[7] = -g_cameraDistance * cameraY;
        viewMatrix[8] = 0.0f; viewMatrix[9] = 0.0f; viewMatrix[10] = 1.0f; viewMatrix[11] = -g_cameraDistance * cameraZ;
        viewMatrix[12] = 0.0f; viewMatrix[13] = 0.0f; viewMatrix[14] = 0.0f; viewMatrix[15] = 1.0f;
        
        // 组合MVP矩阵（简化为只使用投影矩阵）
        for(int i = 0; i < 16; i++) {
            mvpMatrix[i] = projMatrix[i];
        }
        
        // 设置uniforms
        glUniformMatrix4fv(gMVPMatrixHandle, 1, GL_FALSE, mvpMatrix);
        glUniform1f(gPointSizeHandle, 8.0f);  // 小点便于观察细节
        
        LOGI("Checking SLAM system: %p", g_pSLAM);
        
        // 检查是否有SLAM数据
        if (g_pSLAM && g_pSLAM->mpTracker && g_pSLAM->mpTracker->mpMap) {
            std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->mpTracker->mpMap->GetAllMapPoints();
            LOGI("Found SLAM point cloud: %d points", (int)vpMPs.size());
            
            if (!vpMPs.empty()) {
                std::vector<float> vertices;
                std::vector<float> colors;
                
                // 分析点云范围
                float minX = FLT_MAX, maxX = -FLT_MAX;
                float minY = FLT_MAX, maxY = -FLT_MAX;
                float minZ = FLT_MAX, maxZ = -FLT_MAX;
                
                std::vector<cv::Point3f> validPoints;
                int validCount = 0;
                for (size_t i = 0; i < vpMPs.size() && validCount < 500; i++) {  // 增加到500个点
                    if (vpMPs[i] && !vpMPs[i]->isBad()) {
                        cv::Mat pos = vpMPs[i]->GetWorldPos();
                        if (!pos.empty() && pos.rows >= 3) {
                            float x = pos.at<float>(0);
                            float y = pos.at<float>(1);
                            float z = pos.at<float>(2);
                            
                            validPoints.push_back(cv::Point3f(x, y, z));
                            
                            minX = std::min(minX, x); maxX = std::max(maxX, x);
                            minY = std::min(minY, y); maxY = std::max(maxY, y);
                            minZ = std::min(minZ, z); maxZ = std::max(maxZ, z);
                            
                            validCount++;
                        }
                    }
                }
                
                if (!validPoints.empty()) {
                    // 计算归一化参数
                    float centerX = (minX + maxX) * 0.5f;
                    float centerY = (minY + maxY) * 0.5f;
                    float centerZ = (minZ + maxZ) * 0.5f;
                    
                    float rangeX = maxX - minX;
                    float rangeY = maxY - minY;
                    float rangeZ = maxZ - minZ;
                    float maxRange = std::max({rangeX, rangeY, rangeZ});
                    float scale = (maxRange > 0) ? (1.5f / maxRange) : 1.0f;  // 较大的显示范围
                    
                    LOGI("Point cloud - Range: X[%.2f], Y[%.2f], Z[%.2f], Scale: %.3f", 
                         rangeX, rangeY, rangeZ, scale);
                    
                    // 生成归一化的顶点和颜色数据
                    for (const auto& pt : validPoints) {
                        // 归一化到[-0.75, 0.75]范围
                        float x = (pt.x - centerX) * scale;
                        float y = (pt.y - centerY) * scale;
                        float z = (pt.z - centerZ) * scale;
                        
                        vertices.push_back(x);
                        vertices.push_back(y);
                        vertices.push_back(z);
                        
                        // 根据深度和位置设置颜色
                        float depth = (z + 0.75f) / 1.5f; // 映射到[0,1]
                        float height = (y + 0.75f) / 1.5f;
                        
                        colors.push_back(1.0f - depth * 0.7f);  // 红色：远处亮，近处暗
                        colors.push_back(depth * 0.8f + 0.2f);  // 绿色：近处亮，远处暗
                        colors.push_back(height * 0.6f + 0.3f); // 蓝色：根据高度变化
                    }
                    
                    LOGI("Rendering %d SLAM points with improved 3D effect", (int)validPoints.size());
                
                    if (!vertices.empty()) {
                    // 渲染SLAM点云
                    glEnableVertexAttribArray(gPositionHandle);
                    glEnableVertexAttribArray(gColorHandle);
                    
                    glVertexAttribPointer(gPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertices.data());
                    glVertexAttribPointer(gColorHandle, 3, GL_FLOAT, GL_FALSE, 0, colors.data());
                    
                    glDrawArrays(GL_POINTS, 0, vertices.size() / 3);
                    
                    glDisableVertexAttribArray(gPositionHandle);
                    glDisableVertexAttribArray(gColorHandle);
                    
                    LOGI("Successfully rendered %d bright yellow SLAM points", (int)(vertices.size() / 3));
                    }
                }
            }
        } else {
            // 如果没有SLAM数据，渲染立体3D测试点
            LOGI("No SLAM data, rendering 3D test points");
            
            float testVertices[] = {
                // 3D立体布局的测试点
                0.0f,  0.0f,  0.0f,    // 中心
                0.3f,  0.0f,  0.0f,    // X轴正方向
                -0.3f, 0.0f,  0.0f,    // X轴负方向
                0.0f,  0.3f,  0.0f,    // Y轴正方向
                0.0f, -0.3f,  0.0f,    // Y轴负方向
                0.0f,  0.0f,  0.3f,    // Z轴正方向
                0.0f,  0.0f, -0.3f,    // Z轴负方向
                0.2f,  0.2f,  0.2f,    // 对角线1
                -0.2f, -0.2f, -0.2f,   // 对角线2
            };
            
            float testColors[] = {
                1.0f, 1.0f, 1.0f,     // 白色中心
                1.0f, 0.0f, 0.0f,     // 红色X+
                0.5f, 0.0f, 0.0f,     // 暗红X-
                0.0f, 1.0f, 0.0f,     // 绿色Y+
                0.0f, 0.5f, 0.0f,     // 暗绿 Y-
                0.0f, 0.0f, 1.0f,     // 蓝色Z+
                0.0f, 0.0f, 0.5f,     // 暗蓝 Z-
                1.0f, 1.0f, 0.0f,     // 黄色
                1.0f, 0.0f, 1.0f,     // 紫色
            };
            
            glEnableVertexAttribArray(gPositionHandle);
            glEnableVertexAttribArray(gColorHandle);
            
            glVertexAttribPointer(gPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, testVertices);
            glVertexAttribPointer(gColorHandle, 3, GL_FLOAT, GL_FALSE, 0, testColors);
            
            glDrawArrays(GL_POINTS, 0, 9);
            
            glDisableVertexAttribArray(gPositionHandle);
            glDisableVertexAttribArray(gColorHandle);
            
            LOGI("Successfully rendered 9 3D test points");
        }
        
        // 检查OpenGL错误
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            LOGE("OpenGL error: 0x%x", error);
        } else {
            LOGI("Render frame completed successfully");
        }
        
    } catch (...) {
        LOGE("Exception during 3D rendering");
    }
    
    LOGI("=== 3D RENDER FRAME END ===");
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetViewport(JNIEnv *env, jclass clazz, jint width, jint height) {
    LOGI("=== 3D VIEWPORT SET: %d x %d ===", width, height);
    g_surfaceWidth = width;
    g_surfaceHeight = height;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetSLAMSystem(JNIEnv *env, jclass clazz, jlong slamPtr) {
    LOGI("=== 3D SLAM SYSTEM SET ===");
    g_pSLAM = reinterpret_cast<ORB_SLAM2::System*>(slamPtr);
    LOGI("SLAM system pointer: %p", g_pSLAM);
    if (g_pSLAM) {
        LOGI("SLAM system successfully linked to 3D viewer");
    } else {
        LOGE("SLAM system pointer is null!");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnTouch(JNIEnv *env, jclass clazz, jfloat deltaX, jfloat deltaY) {
    // 更新相机角度
    g_cameraAngleY += deltaX * 0.01f;
    g_cameraAngleX += deltaY * 0.01f;
    
    // 限制X轴旋转角度
    if (g_cameraAngleX > M_PI/2.0f) g_cameraAngleX = M_PI/2.0f;
    if (g_cameraAngleX < -M_PI/2.0f) g_cameraAngleX = -M_PI/2.0f;
    
    LOGI("Camera angles updated: X=%.2f, Y=%.2f", g_cameraAngleX, g_cameraAngleY);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnScale(JNIEnv *env, jclass clazz, jfloat scaleFactor) {
    // 更新相机距离
    g_cameraDistance /= scaleFactor;
    
    // 限制相机距离范围
    if (g_cameraDistance < 0.5f) g_cameraDistance = 0.5f;
    if (g_cameraDistance > 10.0f) g_cameraDistance = 10.0f;
    
    LOGI("Camera distance updated: %.2f", g_cameraDistance);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeResetView(JNIEnv *env, jclass clazz) {
    LOGI("=== 3D VIEW RESET ===");
    g_cameraDistance = 3.0f;
    g_cameraAngleX = 0.0f;
    g_cameraAngleY = 0.0f;
    LOGI("Camera view reset to default position");
}