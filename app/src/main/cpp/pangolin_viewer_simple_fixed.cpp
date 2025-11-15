#include <jni.h>
#include <android/log.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <vector>
#include <string>
#include <mutex>
#include <cmath>
#include <algorithm>
#include <float.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "System.h"
#include "grid_map_generator.h"

// 日志宏定义
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "PointCloudViewer", __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, "PointCloudViewer", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "PointCloudViewer", __VA_ARGS__)

// 前置声明
static float g_cameraAngleX = -0.3f;
static float g_cameraAngleY = 0.0f;
static float g_cameraDistance = 5.0f;  // 拉近相机，更好看到点云
static std::mutex g_viewerMutex;

// 自动居中相关变量
static bool g_autoCenter = true;  // 是否启用自动居中
static float g_pointCloudCenterX = 0.0f;
static float g_pointCloudCenterY = 0.0f;
static float g_pointCloudCenterZ = 0.0f;
static float g_pointCloudScale = 1.0f;
static int g_framesSinceLastCenter = 0;
static const int RECENTER_INTERVAL = 60;  // 每60帧重新计算一次中心
static bool g_userInteracting = false;  // 用户是否正在交互
static int g_userInteractionFrames = 0;  // 用户交互后的帧数
static const int USER_INTERACTION_DELAY = 120;  // 用户交互后120帧内不进行自动调整

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnTouch(JNIEnv *env, jclass clazz, jfloat deltaX, jfloat deltaY) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    // 增加触摸灵敏度，从0.005f改为0.008f让旋转更灵敏
    float oldAngleX = g_cameraAngleX;
    float oldAngleY = g_cameraAngleY;
    
    g_cameraAngleY += deltaX * 0.008f;
    g_cameraAngleX += deltaY * 0.008f;
    
    // 限制X轴旋转角度避免翻转
    g_cameraAngleX = std::max(-1.5f, std::min(1.5f, g_cameraAngleX));
    
    // 标记用户正在交互
    g_userInteracting = true;
    g_userInteractionFrames = 0;
    
    LOGI("Touch control - deltaX=%.2f, deltaY=%.2f, angles: X=%.2f->%.2f, Y=%.2f->%.2f", 
         deltaX, deltaY, oldAngleX, g_cameraAngleX, oldAngleY, g_cameraAngleY);
}

// 缩放控制
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeOnScale(JNIEnv *env, jclass clazz, jfloat scaleFactor) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    float oldDistance = g_cameraDistance;
    
    // 正确的缩放逻辑：
    // scaleFactor > 1.0 表示放大手势（双指分开），应该让相机距离减小（拉近）
    // scaleFactor < 1.0 表示缩小手势（双指合拢），应该让相机距离增大（推远）
    // 使用反比关系：g_cameraDistance /= scaleFactor
    g_cameraDistance /= scaleFactor;
    
    // 大幅扩大相机距离范围，允许极近距离观察和极远距离总览
    g_cameraDistance = std::max(0.1f, std::min(200.0f, g_cameraDistance));
    
    // 标记用户正在交互
    g_userInteracting = true;
    g_userInteractionFrames = 0;
    
    LOGI("Scale control - factor=%.3f, distance: %.2f->%.2f", scaleFactor, oldDistance, g_cameraDistance);
}

// 自动居中控制
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeToggleAutoCenter(JNIEnv *env, jclass clazz) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_autoCenter = !g_autoCenter;
    if (g_autoCenter) {
        g_framesSinceLastCenter = RECENTER_INTERVAL;  // 立即触发重新居中
    }
    LOGI("Auto-center toggled: %s", g_autoCenter ? "ENABLED" : "DISABLED");
}

// 重置视角
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeResetView(JNIEnv *env, jclass clazz) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_cameraAngleX = -0.3f;
    g_cameraAngleY = 0.0f;
    g_cameraDistance = 5.0f;
    g_framesSinceLastCenter = RECENTER_INTERVAL;  // 触发重新居中
    LOGI("View reset to default position");
}

// 全局变量
static GLuint gProgram = 0;
static GLint gPositionHandle = 0;
static GLint gColorHandle = 0;
static GLint gMVPMatrixHandle = 0;
static GLint gPointSizeHandle = 0;

// 更多全局变量
static int g_surfaceWidth = 800;
static int g_surfaceHeight = 600;

// SLAM系统指针
static ORB_SLAM2::System* g_pSLAM = nullptr;

// 追踪状态监控变量
static int g_lastTrackingState = -1;
static int g_trackingLostFrames = 0;
static int g_totalFrames = 0;
static float g_trackingSuccessRate = 100.0f;

// 尺度校正相关变量
static float g_knownCameraHeight = 1.2f;  // 已知的相机高度 (米),默认 1.2m
static float g_currentScaleFactor = 1.0f; // 当前累积的尺度校正因子
static bool g_scaleCalibrated = false;    // 是否已完成尺度校正
static int g_scaleCalibrationCount = 0;   // 尺度校正次数

// 着色器源码
const char* vertexShaderSource = R"(
attribute vec4 aPosition;
attribute vec3 aColor;
uniform mat4 uMVPMatrix;
uniform float uPointSize;
varying vec3 vColor;
void main() {
    gl_Position = uMVPMatrix * aPosition;
    gl_PointSize = uPointSize;
    vColor = aColor;
}
)";

const char* fragmentShaderSource = R"(
precision mediump float;
varying vec3 vColor;
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

GLuint loadShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (shader) {
        glShaderSource(shader, 1, &source, NULL);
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
                    LOGE("Shader compile error: %s", buf);
                    free(buf);
                }
                glDeleteShader(shader);
                shader = 0;
            }
        }
    }
    return shader;
}

GLuint createProgram(const char* vertexSource, const char* fragmentSource) {
    GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexSource);
    if (!vertexShader) return 0;
    
    GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!fragmentShader) return 0;
    
    GLuint program = glCreateProgram();
    if (program) {
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);
        GLint linkStatus = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);
        if (linkStatus != GL_TRUE) {
            GLint bufLength = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &bufLength);
            if (bufLength) {
                char* buf = (char*) malloc(bufLength);
                if (buf) {
                    glGetProgramInfoLog(program, bufLength, NULL, buf);
                    LOGE("Program link error: %s", buf);
                    free(buf);
                }
            }
            glDeleteProgram(program);
            program = 0;
        }
    }
    return program;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeInitViewer(JNIEnv *env, jclass clazz) {
    LOGI("=== 3D VIEWER INIT START ===");
    
    // 检查OpenGL版本
    const char* version = (const char*)glGetString(GL_VERSION);
    const char* renderer = (const char*)glGetString(GL_RENDERER);
    LOGI("OpenGL Version: %s", version ? version : "Unknown");
    LOGI("OpenGL Renderer: %s", renderer ? renderer : "Unknown");
    
    // 创建着色器程序
    LOGI("Creating shader program...");
    gProgram = createProgram(vertexShaderSource, fragmentShaderSource);
    if (!gProgram) {
        LOGE("Failed to create shader program");
        return;
    }
    LOGI("Shader program created successfully: %d", gProgram);
    
    // 获取属性位置
    gPositionHandle = glGetAttribLocation(gProgram, "aPosition");
    gColorHandle = glGetAttribLocation(gProgram, "aColor");
    gMVPMatrixHandle = glGetUniformLocation(gProgram, "uMVPMatrix");
    gPointSizeHandle = glGetUniformLocation(gProgram, "uPointSize");
    
    LOGI("Shader handles - Position: %d, Color: %d, MVP: %d, PointSize: %d", 
         gPositionHandle, gColorHandle, gMVPMatrixHandle, gPointSizeHandle);
    
    // 验证所有句柄都有效
    if (gPositionHandle < 0 || gColorHandle < 0 || gMVPMatrixHandle < 0 || gPointSizeHandle < 0) {
        LOGE("Invalid shader handles detected!");
        return;
    }
    
    // 启用3D渲染选项
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    
    LOGI("=== 3D VIEWER INIT COMPLETED SUCCESSFULLY ===");
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRenderFrame(JNIEnv *env, jclass clazz) {
    // 减少日志输出，只在需要时显示
    static int frameCount = 0;
    bool showDebugInfo = (frameCount % 300 == 0); // 每300帧显示一次调试信息
    
    if (showDebugInfo) {
        LOGI("=== 3D RENDER FRAME %d ===", frameCount);
    }
    
    if (gProgram == 0) {
        LOGE("Shader program not initialized!");
        return;
    }
    
    try {
        std::lock_guard<std::mutex> lock(g_viewerMutex);
        
        // 清除屏幕为深蓝色
        glClearColor(0.05f, 0.05f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // 优化深度测试设置以减少点云湮没
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);  // 改为 <= 允许相同深度的点显示
        
        // 启用多重采样抗锯齿（如果支持）
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // 使用着色器程序
        glUseProgram(gProgram);
        
        // 创建3D相机变换矩阵 (MVP = Model * View * Projection)
        float mvpMatrix[16];
        
        // 1. 投影矩阵 (透视投影) - 优化视野和裁剪范围
        float aspect = (float)g_surfaceWidth / (float)g_surfaceHeight;
        float fov = 75.0f * M_PI / 180.0f;  // 增大到75度视野角，看到更多点
        float near = 0.01f;  // 更近的近裁剪面，避免近处点被裁剪
        float far = 500.0f;  // 更远的远裁剪面，容纳大范围点云
        
        // 简化的透视投影矩阵
        float f = 1.0f / tan(fov / 2.0f);
        float projMatrix[16] = {
            f/aspect, 0.0f, 0.0f, 0.0f,
            0.0f, f, 0.0f, 0.0f,
            0.0f, 0.0f, -(far+near)/(far-near), -2.0f*far*near/(far-near),
            0.0f, 0.0f, -1.0f, 0.0f
        };
        
        // 2. 视图矩阵 (相机变换)
        float cosX = cos(g_cameraAngleX);
        float sinX = sin(g_cameraAngleX);
        float cosY = cos(g_cameraAngleY);
        float sinY = sin(g_cameraAngleY);
        
        // 相机位置 (球坐标转换为笛卡尔坐标)
        float camX = g_cameraDistance * cosX * sinY;
        float camY = g_cameraDistance * sinX;
        float camZ = g_cameraDistance * cosX * cosY;
        
        // 简化的视图矩阵 (LookAt 实现)
        float viewMatrix[16] = {
            cosY, sinX*sinY, -cosX*sinY, 0.0f,
            0.0f, cosX, sinX, 0.0f,
            sinY, -sinX*cosY, cosX*cosY, 0.0f,
            0.0f, 0.0f, -g_cameraDistance, 1.0f
        };
        
        // 3. 模型矩阵 (单位矩阵，点云不需要额外变换)
        float modelMatrix[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };
        
        // 计算MVP = Projection * View * Model (简化计算)
        // 这里直接组合投影和视图矩阵的关键部分
        mvpMatrix[0] = f/aspect * cosY;
        mvpMatrix[1] = f/aspect * sinX * sinY;
        mvpMatrix[2] = -f/aspect * cosX * sinY;
        mvpMatrix[3] = 0.0f;
        
        mvpMatrix[4] = 0.0f;
        mvpMatrix[5] = f * cosX;
        mvpMatrix[6] = f * sinX;
        mvpMatrix[7] = 0.0f;
        
        mvpMatrix[8] = f * sinY;
        mvpMatrix[9] = -f * sinX * cosY;
        mvpMatrix[10] = f * cosX * cosY - (far+near)/(far-near);
        mvpMatrix[11] = -1.0f;
        
        mvpMatrix[12] = 0.0f;
        mvpMatrix[13] = 0.0f;
        mvpMatrix[14] = -g_cameraDistance - 2.0f*far*near/(far-near);
        mvpMatrix[15] = g_cameraDistance;
        
        // 设置uniforms
        glUniformMatrix4fv(gMVPMatrixHandle, 1, GL_FALSE, mvpMatrix);
        glUniform1f(gPointSizeHandle, 16.0f);  // SLAM点云用中等尺寸
        
        // 每100帧输出一次相机状态，避免日志过多
        if (frameCount % 100 == 0) {
            LOGI("3D Camera - AngleX: %.2f, AngleY: %.2f, Distance: %.2f", 
                 g_cameraAngleX, g_cameraAngleY, g_cameraDistance);
        }
        frameCount++;
        
        // 检查SLAM系统 - 减少日志输出
        if (showDebugInfo) {
            LOGI("=== SLAM Check Start ===");
            LOGI("Checking SLAM system: %s", (g_pSLAM ? "Valid" : "NULL"));
        }
        
        bool hasSLAMData = false;
        if (g_pSLAM) {
            std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
            if (showDebugInfo) {
                LOGI("Found SLAM all map points: %d points", (int)vpMPs.size());
            }
            
            if (!vpMPs.empty()) {
                std::vector<float> vertices;
                std::vector<float> colors;
                
                // 第一遍：计算点云边界框用于自动居中
                float minX = FLT_MAX, maxX = -FLT_MAX;
                float minY = FLT_MAX, maxY = -FLT_MAX;
                float minZ = FLT_MAX, maxZ = -FLT_MAX;
                std::vector<cv::Point3f> validPoints;
                
                // 显示更多点云，提高密度，降低筛选要求
                int count = 0;
                int totalCount = 0;
                int maxPoints = std::min((int)vpMPs.size(), 8000);  // 增加到8000个点
                
                if (showDebugInfo) {
                    LOGI("Processing %d total map points, target: %d", (int)vpMPs.size(), maxPoints);
                }
                
                for (size_t i = 0; i < vpMPs.size() && count < maxPoints; i++) {
                    totalCount++;
                    // 严格过滤：必须不为null，不是坏点，且有足够观测
                    if (vpMPs[i] && !vpMPs[i]->isBad()) {
                        // 检查观测次数（至少被2个关键帧观测到才算稳定）
                        if (vpMPs[i]->Observations() < 2) {
                            continue;  // 跳过观测次数太少的不稳定点
                        }
                        
                        cv::Mat pos = vpMPs[i]->GetWorldPos();
                        if (!pos.empty() && pos.rows >= 3) {
                            // 获取原始坐标（不缩放）
                            float origX = pos.at<float>(0);
                            float origY = pos.at<float>(1);
                            float origZ = pos.at<float>(2);
                            
                            // 更严格的坐标检查（收紧范围到50米内，避免异常值）
                            if (std::isfinite(origX) && std::isfinite(origY) && std::isfinite(origZ) && 
                                std::abs(origX) < 50.0f && std::abs(origY) < 50.0f && std::abs(origZ) < 50.0f) {
                                
                                // 收集有效点用于边界框计算
                                validPoints.push_back(cv::Point3f(origX, origY, origZ));
                                
                                // 更新边界框
                                minX = std::min(minX, origX); maxX = std::max(maxX, origX);
                                minY = std::min(minY, origY); maxY = std::max(maxY, origY);
                                minZ = std::min(minZ, origZ); maxZ = std::max(maxZ, origZ);
                                count++;
                            } else {
                                // 记录被过滤的点（坐标不合理）
                                if (showDebugInfo && totalCount % 500 == 0) {
                                    LOGI("Filtered point %d: invalid coordinates x=%.2f, y=%.2f, z=%.2f", 
                                         totalCount, origX, origY, origZ);
                                }
                            }
                        } else {
                            // 记录被过滤的点（矩阵为空）
                            if (showDebugInfo && totalCount % 500 == 0) {
                                LOGI("Filtered point %d: empty position matrix", totalCount);
                            }
                        }
                    } else {
                        // 记录被过滤的点（null指针）
                        if (showDebugInfo && totalCount % 500 == 0) {
                            LOGI("Filtered point %d: null pointer", totalCount);
                        }
                    }
                }
                
                // 自动居中计算
                if (!validPoints.empty() && g_autoCenter) {
                    g_framesSinceLastCenter++;
                    
                    // 更新用户交互状态
                    if (g_userInteracting) {
                        g_userInteractionFrames++;
                        if (g_userInteractionFrames >= USER_INTERACTION_DELAY) {
                            g_userInteracting = false;
                            g_userInteractionFrames = 0;
                        }
                    }
                    
                    // 只有在用户没有交互时才进行自动居中
                    if (!g_userInteracting && (g_framesSinceLastCenter >= RECENTER_INTERVAL || g_framesSinceLastCenter == 1)) {
                        // 计算点云中心
                        float centerX = (minX + maxX) * 0.5f;
                        float centerY = (minY + maxY) * 0.5f;
                        float centerZ = (minZ + maxZ) * 0.5f;
                        
                        // 计算点云尺寸
                        float rangeX = maxX - minX;
                        float rangeY = maxY - minY;
                        float rangeZ = maxZ - minZ;
                        float maxRange = std::max({rangeX, rangeY, rangeZ});
                        
                        // 平滑更新中心点（避免跳跃）
                        float alpha = 0.1f;  // 平滑系数
                        g_pointCloudCenterX = g_pointCloudCenterX * (1.0f - alpha) + centerX * alpha;
                        g_pointCloudCenterY = g_pointCloudCenterY * (1.0f - alpha) + centerY * alpha;
                        g_pointCloudCenterZ = g_pointCloudCenterZ * (1.0f - alpha) + centerZ * alpha;
                        
                        // 自适应相机距离（基于点云尺寸）- 只在非用户交互时调整
                        float targetDistance = maxRange * 1.5f;  // 距离为点云最大尺寸的1.5倍，更近的观察
                        targetDistance = std::max(1.0f, std::min(50.0f, targetDistance));  // 扩大范围限制
                        g_cameraDistance = g_cameraDistance * (1.0f - alpha) + targetDistance * alpha;
                        
                        if (showDebugInfo || g_framesSinceLastCenter == 1) {
                            LOGI("Auto-center: Point cloud range X[%.3f,%.3f] Y[%.3f,%.3f] Z[%.3f,%.3f]", 
                                 minX, maxX, minY, maxY, minZ, maxZ);
                            LOGI("Auto-center: Center(%.3f,%.3f,%.3f), Distance=%.3f, MaxRange=%.3f", 
                                 g_pointCloudCenterX, g_pointCloudCenterY, g_pointCloudCenterZ, g_cameraDistance, maxRange);
                        }
                        
                        g_framesSinceLastCenter = 0;
                    } else if (g_userInteracting && showDebugInfo) {
                        LOGI("Auto-center paused: User interaction detected, frames since interaction: %d", 
                             g_userInteractionFrames);
                    }
                }
                
                // 第二遍：使用计算出的中心点来归一化坐标并添加到渲染列表
                int pointIndex = 0;
                int renderIndex = 0;  // 实际渲染的点数计数器
                
                // 计算自适应缩放因子 - 根据点云实际范围动态调整
                float rangeX = maxX - minX;
                float rangeY = maxY - minY;  
                float rangeZ = maxZ - minZ;
                float maxRange = std::max({rangeX, rangeY, rangeZ});
                
                // 根据点云总数量动态调整稀疏化程度 - 尽量显示更多点
                int totalValidPoints = validPoints.size();
                int samplingInterval = 1;
                if (totalValidPoints > 20000) {
                    samplingInterval = 2;  // 极高密度：显示1/2的点
                } else {
                    samplingInterval = 1;  // 其他情况：显示所有点
                }
                
                // 自适应缩放：让点云占据更大的显示空间，大幅增强可视性
                // 使用更大的缩放因子让点云显示更加明显
                float adaptiveScale;
                if (maxRange > 10.0f) {
                    // 大范围点云：占据8个单位显示空间
                    adaptiveScale = 8.0f / maxRange;
                } else if (maxRange > 5.0f) {
                    // 中大范围点云：占据10个单位显示空间
                    adaptiveScale = 10.0f / maxRange;
                } else if (maxRange > 1.0f) {
                    // 中等范围点云：占据15个单位显示空间
                    adaptiveScale = 15.0f / maxRange;
                } else {
                    // 小范围点云：大幅放大
                    adaptiveScale = 25.0f;
                }
                
                if (showDebugInfo) {
                    LOGI("Adaptive scaling: maxRange=%.3f, adaptiveScale=%.3f, samplingInterval=%d", 
                         maxRange, adaptiveScale, samplingInterval);
                }
                
                for (const auto& point : validPoints) {
                    // 使用智能稀疏化策略减少点密度
                    // 跳过当前点如果不在采样间隔内
                    if (pointIndex % samplingInterval != 0) {
                        pointIndex++;
                        continue;
                    }
                    
                    // 使用自适应缩放因子进行归一化
                    float x = (point.x - g_pointCloudCenterX) * adaptiveScale;
                    float y = (point.y - g_pointCloudCenterY) * adaptiveScale;
                    float z = (point.z - g_pointCloudCenterZ) * adaptiveScale;
                    
                    // 极小的空间偏移，保持点云紧凑集中
                    float spreadFactor = 0.001f;  // 极小分散因子，保持点云原始形状
                    float xOffset = sin(pointIndex * 0.1f) * spreadFactor;
                    float yOffset = cos(pointIndex * 0.1f) * spreadFactor;
                    float zOffset = sin(pointIndex * 0.05f) * spreadFactor;
                    
                    // 应用偏移以增强分散效果
                    vertices.push_back(x + xOffset);
                    vertices.push_back(y + yOffset);
                    vertices.push_back(z + zOffset);
                    
                    // 使用深度距离的颜色编码，更好的视觉层次
                    float distance = sqrt(x*x + y*y + z*z);
                    float maxDistance = sqrt(maxRange * maxRange) * adaptiveScale;
                    float normalizedDistance = (maxDistance > 0) ? (distance / maxDistance) : 0.0f;
                    
                    // 深度颜色编码：近处暖色调，远处冷色调
                    colors.push_back(1.0f - normalizedDistance * 0.5f);  // 红色：近处更强
                    colors.push_back(0.6f - normalizedDistance * 0.2f);  // 绿色：中等强度
                    colors.push_back(0.2f + normalizedDistance * 0.6f);  // 蓝色：远处更强
                    
                    pointIndex++;
                    renderIndex++;
                }
                
                if (showDebugInfo) {
                    LOGI("Smart sampling: %d/%d points rendered (interval=%d)", 
                         renderIndex, (int)validPoints.size(), samplingInterval);
                }
            
            if (showDebugInfo) {
                LOGI("Point filtering stats: %d/%d total points, %d valid points displayed", 
                     totalCount, (int)vpMPs.size(), (int)validPoints.size());
                if (!validPoints.empty()) {
                    LOGI("Point cloud distribution: X[%.3f,%.3f] Y[%.3f,%.3f] Z[%.3f,%.3f]", 
                         minX, maxX, minY, maxY, minZ, maxZ);
                    LOGI("Rendering with depth offset to prevent occlusion");
                }
            }
                
                if (!vertices.empty()) {
                    // 优化点云渲染设置，确保所有点都可见
                    glDisable(GL_CULL_FACE);  // 禁用面剔除，确保所有点都可见
                    
                    // 启用混合模式改善深度渲染
                    glEnable(GL_BLEND);
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                    
                    // 调整深度测试设置
                    glDepthFunc(GL_LEQUAL);
                    glDepthMask(GL_TRUE);
                    
                    // 根据稀疏化后的点数量调整点的大小
                    int renderedPointCount = vertices.size() / 3;
                    float pointSize;
                    if (renderedPointCount > 3000) {
                        pointSize = 8.0f;   // 高密度稀疏后：小点
                    } else if (renderedPointCount > 1000) {
                        pointSize = 12.0f;  // 中密度稀疏后：中等点
                    } else if (renderedPointCount > 300) {
                        pointSize = 16.0f;  // 低密度稀疏后：较大点
                    } else {
                        pointSize = 20.0f;  // 极低密度：大点，确保可见
                    }
                    
                    glUniform1f(gPointSizeHandle, pointSize);
                    
                    if (showDebugInfo) {
                        LOGI("Rendering %d sparse points with size %.1f", renderedPointCount, pointSize);
                    }
                    
                    glEnableVertexAttribArray(gPositionHandle);
                    glEnableVertexAttribArray(gColorHandle);
                    
                    glVertexAttribPointer(gPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertices.data());
                    glVertexAttribPointer(gColorHandle, 3, GL_FLOAT, GL_FALSE, 0, colors.data());
                    
                    glDrawArrays(GL_POINTS, 0, vertices.size() / 3);
                    
                    glDisableVertexAttribArray(gPositionHandle);
                    glDisableVertexAttribArray(gColorHandle);
                    
                    hasSLAMData = true;
                    if (showDebugInfo || count > 0) {
                        LOGI("Successfully rendered %d SLAM points (ORANGE color, max: %d)", count, maxPoints);
                    }
                } else {
                    if (showDebugInfo) {
                        LOGI("No valid vertices to render");
                    }
                }
            } else {
                if (showDebugInfo) {
                    LOGI("SLAM point cloud is empty");
                }
            }
        }
        
        // 总是渲染测试点云，方便调试
        if (showDebugInfo) {
            LOGI("=== Rendering Coordinate System ===");
        }
        
        // 渲染坐标系参考线（用线段代替单点）
        std::vector<float> axisVertices;
        std::vector<float> axisColors;
        
        // X轴 - 红色线（从原点到正X方向）
        for (int i = 0; i <= 20; i++) {
            float t = i / 20.0f;
            axisVertices.push_back(t * 5.0f); // X
            axisVertices.push_back(0.0f);     // Y
            axisVertices.push_back(0.0f);     // Z
            axisColors.push_back(1.0f);       // 红
            axisColors.push_back(0.0f);       // 绿
            axisColors.push_back(0.0f);       // 蓝
        }
        
        // Y轴 - 绿色线（从原点到正Y方向）
        for (int i = 0; i <= 20; i++) {
            float t = i / 20.0f;
            axisVertices.push_back(0.0f);     // X
            axisVertices.push_back(t * 5.0f); // Y
            axisVertices.push_back(0.0f);     // Z
            axisColors.push_back(0.0f);       // 红
            axisColors.push_back(1.0f);       // 绿
            axisColors.push_back(0.0f);       // 蓝
        }
        
        // Z轴 - 白色线（从原点到正Z方向）- 修改为白色以便在蓝色背景下可见
        for (int i = 0; i <= 20; i++) {
            float t = i / 20.0f;
            axisVertices.push_back(0.0f);     // X
            axisVertices.push_back(0.0f);     // Y
            axisVertices.push_back(t * 5.0f); // Z
            axisColors.push_back(1.0f);       // 红（白色）
            axisColors.push_back(1.0f);       // 绿（白色）
            axisColors.push_back(1.0f);       // 蓝（白色）
        }
        
        // 渲染坐标轴
        if (!axisVertices.empty()) {
            glUniform1f(gPointSizeHandle, 20.0f);  // 坐标轴用较大的点
            
            glEnableVertexAttribArray(gPositionHandle);
            glEnableVertexAttribArray(gColorHandle);
            
            glVertexAttribPointer(gPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, axisVertices.data());
            glVertexAttribPointer(gColorHandle, 3, GL_FLOAT, GL_FALSE, 0, axisColors.data());
            
            glDrawArrays(GL_POINTS, 0, axisVertices.size() / 3);
            
            glDisableVertexAttribArray(gPositionHandle);
            glDisableVertexAttribArray(gColorHandle);
            
            if (showDebugInfo) {
                LOGI("Rendered coordinate system: X(red), Y(green), Z(white) with %d axis points", (int)(axisVertices.size() / 3));
            }
        }
        
        LOGI("=== Test cube rendering disabled ===");
        
        // 检查OpenGL错误
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            LOGE("OpenGL error: 0x%x", error);
        } else if (showDebugInfo) {
            LOGI("Render frame completed successfully");
        }
        
    } catch (...) {
        LOGE("Exception during 3D rendering");
    }
    
    if (showDebugInfo) {
        LOGI("=== 3D RENDER FRAME END ===");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetViewport(JNIEnv *env, jclass clazz, jint width, jint height) {
    LOGI("=== 3D VIEWPORT SET: %d x %d ===", width, height);
    g_surfaceWidth = width;
    g_surfaceHeight = height;
    glViewport(0, 0, width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetSLAMSystem(JNIEnv *env, jclass clazz, jlong slamPtr) {
    LOGI("=== 3D SET SLAM SYSTEM: %p ===", (void*)slamPtr);
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_pSLAM = reinterpret_cast<ORB_SLAM2::System*>(slamPtr);
}

// XYZ轴控制方法
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRotateX(JNIEnv *env, jclass clazz, jfloat angle) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_cameraAngleX += angle * 0.02f;  // 增大灵敏度
    g_cameraAngleX = std::max(-1.5f, std::min(1.5f, g_cameraAngleX));
    
    // 标记用户正在交互
    g_userInteracting = true;
    g_userInteractionFrames = 0;
    
    LOGI("X axis rotation: %.2f (angle input: %.2f)", g_cameraAngleX, angle);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRotateY(JNIEnv *env, jclass clazz, jfloat angle) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_cameraAngleY += angle * 0.02f;  // 增大灵敏度
    
    // 标记用户正在交互
    g_userInteracting = true;
    g_userInteractionFrames = 0;
    
    LOGI("Y axis rotation: %.2f (angle input: %.2f)", g_cameraAngleY, angle);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeZoom(JNIEnv *env, jclass clazz, jfloat direction) {
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    g_cameraDistance += direction * 0.2f;  // 增大缩放灵敏度
    g_cameraDistance = std::max(0.1f, std::min(200.0f, g_cameraDistance));
    
    // 标记用户正在交互
    g_userInteracting = true;
    g_userInteractionFrames = 0;
    
    LOGI("Zoom distance: %.2f (direction input: %.2f)", g_cameraDistance, direction);
}

// 全局2D栅格地图生成器
static GridMapGenerator* g_gridMapGenerator = nullptr;
static cv::Mat g_lastGridMap;
static cv::Mat g_lastGridMapVisualization;

/**
 * 获取相机轨迹（所有关键帧位置）
 * 注意：System类没有GetAllKeyFrames方法，需要通过Map获取
 */
std::vector<cv::Mat> getCameraTrajectory() {
    // 由于System类没有直接访问关键帧的方法，我们使用一个简化的方法
    // 从地图点推断相机轨迹
    std::vector<cv::Mat> trajectory;
    
    // 警告：由于没有关键帧访问权限，闭环检测功能暂时禁用
    LOGW("Camera trajectory extraction disabled: System class does not expose GetAllKeyFrames()");
    LOGW("Loop closure check will be skipped");
    
    return trajectory;
}

/**
 * 检查闭环情况（起点和终点的距离）
 */
float checkLoopClosure(const std::vector<cv::Mat>& trajectory) {
    if (trajectory.empty()) {
        LOGW("Loop closure check disabled: trajectory extraction not available");
        return -1.0f;
    }
    
    if (trajectory.size() < 10) {
        LOGW("Trajectory too short for loop closure check (need >= 10 keyframes)");
        return -1.0f;
    }
    
    // 起点（前5个关键帧的平均位置）
    cv::Mat startPos = cv::Mat::zeros(3, 1, CV_32F);
    int startCount = std::min(5, (int)trajectory.size());
    for (int i = 0; i < startCount; i++) {
        startPos += trajectory[i];
    }
    startPos /= (float)startCount;
    
    // 终点（后5个关键帧的平均位置）
    cv::Mat endPos = cv::Mat::zeros(3, 1, CV_32F);
    int n = trajectory.size();
    for (int i = n-5; i < n; i++) {
        endPos += trajectory[i];
    }
    endPos /= 5.0f;
    
    float distance = cv::norm(startPos - endPos);
    
    LOGI("Loop closure check:");
    LOGI("  Start: (%.2f, %.2f, %.2f)",
         startPos.at<float>(0), startPos.at<float>(1), startPos.at<float>(2));
    LOGI("  End:   (%.2f, %.2f, %.2f)",
         endPos.at<float>(0), endPos.at<float>(1), endPos.at<float>(2));
    LOGI("  Distance: %.3fm", distance);
    
    if (distance < 0.5f) {
        LOGI("✅ Loop closure SUCCESS! (distance < 0.5m)");
    } else if (distance < 1.0f) {
        LOGW("⚠️ Loop closure PARTIAL (0.5m < distance < 1.0m)");
    } else {
        LOGE("❌ Loop closure FAILED! (distance > 1.0m) - SLAM may have drift");
    }
    
    return distance;
}

/**
 * 估计地面高度（用于智能设置2D地图高度范围）
 * 返回估计的地面高度值
 */

/**
 * 相机高度尺度校正
 * 通过已知的相机高度来校正整个地图的尺度
 * @param knownHeight 已知的相机高度 (米)
 * @return 校正因子,如果失败返回 -1.0
 */
extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeCalibrateScaleByHeight(
    JNIEnv *env, jclass clazz, jfloat knownHeight) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (!g_pSLAM) {
        LOGE("Scale calibration failed: SLAM system not initialized");
        return -1.0f;
    }
    
    // 获取当前相机位置
    int state = g_pSLAM->GetTrackingState();
    if (state != 2) {  // 2 = OK
        LOGW("Scale calibration skipped: Tracking state is not OK (state=%d)", state);
        return -1.0f;
    }
    
    // 获取所有地图点,从中估计当前相机高度
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
    if (vpMPs.empty()) {
        LOGE("Scale calibration failed: No map points available");
        return -1.0f;
    }
    
    // 收集所有有效地图点的 Y 坐标 (高度)
    std::vector<float> heights;
    heights.reserve(vpMPs.size());
    
    for (auto* pMP : vpMPs) {
        if (!pMP || pMP->isBad()) continue;
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) continue;
        
        float y = pos.at<float>(1);  // Y 轴是高度
        
        // 过滤异常值 (高度应该在合理范围内)
        if (y > -5.0f && y < 10.0f) {
            heights.push_back(y);
        }
    }
    
    if (heights.empty()) {
        LOGE("Scale calibration failed: No valid height data");
        return -1.0f;
    }
    
    // 使用下四分位数估计地面高度
    std::sort(heights.begin(), heights.end());
    int lowerQuartileIdx = heights.size() / 4;
    float groundHeight = heights[lowerQuartileIdx];
    
    // 估计当前相机高度 (相对于地面)
    // 假设相机在地面以上,取中位数作为参考
    int medianIdx = heights.size() / 2;
    float medianHeight = heights[medianIdx];
    
    // 当前相机高度估计 (地面以上)
    float estimatedCameraHeight = medianHeight - groundHeight;
    
    // 处理异常情况
    if (estimatedCameraHeight <= 0.1f) {
        LOGW("Scale calibration warning: Estimated camera height too small (%.3fm), using absolute median", 
             estimatedCameraHeight);
        estimatedCameraHeight = std::abs(medianHeight);
    }
    
    // 计算尺度校正因子
    float scaleFactor = knownHeight / estimatedCameraHeight;
    
    LOGI("========== Scale Calibration ==========");
    LOGI("Known camera height: %.3f m", knownHeight);
    LOGI("Ground height estimate: %.3f m", groundHeight);
    LOGI("Median height: %.3f m", medianHeight);
    LOGI("Estimated camera height: %.3f m", estimatedCameraHeight);
    LOGI("Scale correction factor: %.3f", scaleFactor);
    LOGI("Map points analyzed: %d / %d", (int)heights.size(), (int)vpMPs.size());
    
    // 检查尺度校正因子是否合理 (0.5x ~ 2.0x)
    if (scaleFactor < 0.5f || scaleFactor > 2.0f) {
        LOGW("⚠️  Scale factor %.3f is outside normal range [0.5, 2.0]", scaleFactor);
        LOGW("    This suggests significant scale drift or incorrect height input");
        LOGW("    Calibration will still be applied, but results may be inaccurate");
    } else {
        LOGI("✅ Scale factor is reasonable");
    }
    
    // 应用尺度校正到所有地图点
    int correctedCount = 0;
    for (auto* pMP : vpMPs) {
        if (!pMP || pMP->isBad()) continue;
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) continue;
        
        // 将位置乘以尺度校正因子
        cv::Mat correctedPos = pos * scaleFactor;
        pMP->SetWorldPos(correctedPos);
        
        correctedCount++;
    }
    
    LOGI("✅ Scale calibration completed:");
    LOGI("   - Corrected %d map points", correctedCount);
    LOGI("   - Scale factor: %.3f (%.1f%% adjustment)", 
         scaleFactor, (scaleFactor - 1.0f) * 100.0f);
    LOGI("======================================");
    
    // 更新全局尺度校正状态
    g_knownCameraHeight = knownHeight;
    g_currentScaleFactor *= scaleFactor;  // 累积校正因子
    g_scaleCalibrated = true;
    g_scaleCalibrationCount++;
    
    return scaleFactor;
}

/**
 * 获取当前尺度校正状态
 * 返回数组: [isCalibrated, currentScaleFactor, calibrationCount]
 */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeGetScaleCalibrationStatus(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    jfloatArray result = env->NewFloatArray(3);
    if (result == nullptr) {
        return nullptr;
    }
    
    float status[3];
    status[0] = g_scaleCalibrated ? 1.0f : 0.0f;
    status[1] = g_currentScaleFactor;
    status[2] = (float)g_scaleCalibrationCount;
    
    env->SetFloatArrayRegion(result, 0, 3, status);
    return result;
}

/**
 * 重置尺度校正状态
 */
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeResetScaleCalibration(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    g_currentScaleFactor = 1.0f;
    g_scaleCalibrated = false;
    g_scaleCalibrationCount = 0;
    
    LOGI("Scale calibration status reset");
}

/**
 * 估计当前相机高度 (用于UI显示)
 * 返回相对于地面的高度估计值
 */
extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeEstimateCameraHeight(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (!g_pSLAM) {
        return -1.0f;
    }
    
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
    if (vpMPs.empty()) {
        return -1.0f;
    }
    
    std::vector<float> heights;
    heights.reserve(vpMPs.size());
    
    for (auto* pMP : vpMPs) {
        if (!pMP || pMP->isBad()) continue;
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) continue;
        
        float y = pos.at<float>(1);
        if (y > -5.0f && y < 10.0f) {
            heights.push_back(y);
        }
    }
    
    if (heights.empty()) {
        return -1.0f;
    }
    
    std::sort(heights.begin(), heights.end());
    int lowerQuartileIdx = heights.size() / 4;
    float groundHeight = heights[lowerQuartileIdx];
    
    int medianIdx = heights.size() / 2;
    float medianHeight = heights[medianIdx];
    
    float estimatedHeight = medianHeight - groundHeight;
    
    if (estimatedHeight <= 0.1f) {
        estimatedHeight = std::abs(medianHeight);
    }
    
    return estimatedHeight;
}

/**
 * 获取SLAM追踪状态
 * 返回值:
 *   -1: 系统未初始化
 *    0: NOT_INITIALIZED
 *    1: INITIALIZING
 *    2: OK (正常追踪)
 *    3: LOST (追踪失败)
 */
extern "C" JNIEXPORT jint JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeGetTrackingState(
    JNIEnv *env, jclass clazz) {
    
    if (!g_pSLAM) {
        return -1;
    }
    
    int state = g_pSLAM->GetTrackingState();
    g_totalFrames++;
    
    // 状态变化时输出详细日志
    if (state != g_lastTrackingState) {
        switch(state) {
            case 0: 
                LOGI("[Tracking State] NOT_INITIALIZED");
                break;
            case 1: 
                LOGI("[Tracking State] INITIALIZING...");
                break;
            case 2: 
                LOGI("[Tracking State] ✅ OK - Tracking successfully!");
                break;
            case 3: 
                LOGW("[Tracking State] ❌ LOST - Attempting relocalization...");
                LOGW("[Tracking Tips] Please:");
                LOGW("     1. Move SLOWER (10cm per second)");
                LOGW("     2. Keep 70%% scene overlap");
                LOGW("     3. Point at TEXTURED objects (books/posters)");
                g_trackingLostFrames++;
                break;
        }
        g_lastTrackingState = state;
    }
    
    // 每100帧输出一次统计
    if (g_totalFrames % 100 == 0 && g_totalFrames > 0) {
        g_trackingSuccessRate = 100.0f * (1.0f - (float)g_trackingLostFrames / g_totalFrames);
        LOGI("[Tracking Stats] Success Rate: %.1f%% (Lost: %d/%d frames)", 
             g_trackingSuccessRate, g_trackingLostFrames, g_totalFrames);
    }
    
    return state;
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeEstimateGroundHeight(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (!g_pSLAM) {
        LOGE("SLAM system not initialized");
        return 0.0f;
    }
    
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
    if (vpMPs.empty()) {
        LOGW("No map points available for ground height estimation");
        return 0.0f;
    }
    
    std::vector<float> heights;
    
    for (auto* pMP : vpMPs) {
        if (!pMP || pMP->isBad()) continue;
        if (pMP->Observations() < 1) continue;
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) continue;
        
        float y = pos.at<float>(1);
        
        // 只收集合理范围内的高度值
        if (y > -2.0f && y < 3.0f && std::isfinite(y)) {
            heights.push_back(y);
        }
    }
    
    if (heights.empty()) {
        LOGW("No valid heights for ground estimation, using default 0.0");
        return 0.0f;
    }
    
    // 排序后取下四分位数（25%分位点）作为地面高度
    // 原理：地面点通常占比较大，且高度较低
    std::sort(heights.begin(), heights.end());
    int idx = heights.size() / 4; // 下四分位数
    float groundHeight = heights[idx];
    
    LOGI("Ground height estimated: %.3fm from %d height samples (min=%.2f, max=%.2f, median=%.2f)",
         groundHeight, (int)heights.size(), 
         heights.front(), heights.back(), heights[heights.size()/2]);
    
    return groundHeight;
}

/**
 * 计算点云边界（返回 [minX, maxX, minZ, maxZ]）
 */
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeCalculateMapBounds(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (!g_pSLAM) {
        LOGE("SLAM system not initialized");
        return nullptr;
    }
    
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
    if (vpMPs.empty()) {
        LOGW("No map points available for bounds calculation");
        return nullptr;
    }
    
    float minX = 1e10f, maxX = -1e10f;
    float minZ = 1e10f, maxZ = -1e10f;
    int validCount = 0;
    
    for (auto* pMP : vpMPs) {
        if (!pMP || pMP->isBad()) continue;
        
        // 诊断模式：移除所有过滤，查看真实点云分布
        // if (pMP->Observations() < 1) continue;  // 已禁用
        
        cv::Mat pos = pMP->GetWorldPos();
        if (pos.rows != 3 || pos.cols != 1) continue;
        
        float x = pos.at<float>(0);
        float y = pos.at<float>(1);
        float z = pos.at<float>(2);
        
        // 诊断模式：移除高度过滤
        // if (y < -0.3f || y > 1.8f) continue;  // 已禁用
        
        // 诊断模式：放宽坐标范围到200m
        if (std::abs(x) > 200.0f || std::abs(z) > 200.0f) continue;
        if (!std::isfinite(x) || !std::isfinite(z)) continue;
        
        LOGI("Valid point: x=%.2f, y=%.2f, z=%.2f", x, y, z);  // 输出前100个点的坐标
        if (validCount < 100) {
            LOGI("  Point %d: (%.2f, %.2f, %.2f)", validCount, x, y, z);
        }
        
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minZ = std::min(minZ, z);
        maxZ = std::max(maxZ, z);
        validCount++;
    }
    
    if (validCount == 0) {
        LOGW("No valid points for bounds calculation");
        return nullptr;
    }
    
    LOGI("Map bounds calculated from %d points: X=[%.2f, %.2f], Z=[%.2f, %.2f]",
         validCount, minX, maxX, minZ, maxZ);
    
    // 🚨 检测SLAM追踪失败
    float rangeX = maxX - minX;
    float rangeZ = maxZ - minZ;
    if (rangeX < 0.5f && rangeZ < 0.5f) {
        LOGW("========================================");
        LOGW("⚠️  SLAM TRACKING FAILURE DETECTED!");
        LOGW("========================================");
        LOGW("Point cloud range: %.2fm x %.2fm (TOO SMALL!)", rangeX, rangeZ);
        LOGW("Camera barely moved in SLAM coordinate system");
        LOGW("");
        LOGW("🔧 SOLUTION:");
        LOGW("  1. RESTART the app completely");
        LOGW("  2. During initialization:");
        LOGW("     - Keep phone STILL for 3-5 seconds");
        LOGW("     - Point at TEXTURED surface (books/posters/keyboard)");
        LOGW("     - Wait until feature points are stable");
        LOGW("  3. When moving:");
        LOGW("     - Move EXTREMELY SLOWLY (< 5cm/sec)");
        LOGW("     - Pause 1 second after each small movement");
        LOGW("     - Keep 70%% overlap between consecutive frames");
        LOGW("========================================");
    }
    
    jfloatArray result = env->NewFloatArray(4);
    if (result != nullptr) {
        float bounds[4] = {minX, maxX, minZ, maxZ};
        env->SetFloatArrayRegion(result, 0, 4, bounds);
    }
    
    return result;
}

/**
 * 初始化2D栅格地图生成器
 */
extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeInitGridMap(
    JNIEnv *env, jclass clazz, 
    jfloat resolution, jfloat minHeight, jfloat maxHeight,
    jint mapWidth, jint mapHeight, 
    jfloat originX, jfloat originZ) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    // 创建或更新配置
    GridMapGenerator::GridMapConfig config;
    config.resolution = resolution;
    config.minHeight = minHeight;
    config.maxHeight = maxHeight;
    config.mapWidth = mapWidth;
    config.mapHeight = mapHeight;
    config.originX = originX;
    config.originZ = originZ;
    
    if (g_gridMapGenerator) {
        delete g_gridMapGenerator;
    }
    g_gridMapGenerator = new GridMapGenerator(config);
    
    LOGI("Grid map generator initialized: res=%.3fm, range=[%.2f,%.2f]m, size=%dx%d, origin=(%.2f, %.2f)",
         resolution, minHeight, maxHeight, mapWidth, mapHeight, originX, originZ);
}

/**
 * 从当前SLAM点云生成2D栅格地图
 * 返回地图数据的Java字节数组
 */
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeGenerateGridMap(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (!g_pSLAM) {
        LOGE("SLAM system not initialized");
        return nullptr;
    }
    
    if (!g_gridMapGenerator) {
        LOGW("Grid map generator not initialized, using default config");
        g_gridMapGenerator = new GridMapGenerator();
    }
    
    // 获取所有地图点
    std::vector<ORB_SLAM2::MapPoint*> vpMPs = g_pSLAM->GetAllMapPoints();
    if (vpMPs.empty()) {
        LOGW("No map points available for grid map generation");
        return nullptr;
    }
    
    // 检查闭环情况
    std::vector<cv::Mat> trajectory = getCameraTrajectory();
    float loopDistance = checkLoopClosure(trajectory);
    
    // 生成栅格地图
    g_lastGridMap = g_gridMapGenerator->generateGridMap(vpMPs);
    g_lastGridMapVisualization = g_gridMapGenerator->visualizeGridMap(g_lastGridMap);
    
    // 获取统计信息
    auto stats = g_gridMapGenerator->getMapStats(g_lastGridMap);
    
    LOGI("Grid map generated successfully: %dx%d, %.1f%% occupied",
         g_lastGridMap.cols, g_lastGridMap.rows, stats.occupancyRate);
    
    // 将地图数据转换为字节数组返回给Java
    int dataSize = g_lastGridMap.rows * g_lastGridMap.cols;
    jbyteArray result = env->NewByteArray(dataSize);
    if (result == nullptr) {
        LOGE("Failed to allocate byte array");
        return nullptr;
    }
    
    env->SetByteArrayRegion(result, 0, dataSize, 
                           reinterpret_cast<const jbyte*>(g_lastGridMap.data));
    
    return result;
}

/**
 * 获取可视化的2D栅格地图（彩色图像）
 * 返回RGB图像数据
 */
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeGetGridMapVisualization(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (g_lastGridMapVisualization.empty()) {
        LOGW("No grid map visualization available");
        return nullptr;
    }
    
    // 将BGR转换为RGB
    cv::Mat rgbImage;
    cv::cvtColor(g_lastGridMapVisualization, rgbImage, cv::COLOR_BGR2RGB);
    
    int dataSize = rgbImage.rows * rgbImage.cols * 3;
    jbyteArray result = env->NewByteArray(dataSize);
    if (result == nullptr) {
        LOGE("Failed to allocate byte array for visualization");
        return nullptr;
    }
    
    env->SetByteArrayRegion(result, 0, dataSize, 
                           reinterpret_cast<const jbyte*>(rgbImage.data));
    
    return result;
}

/**
 * 获取地图尺寸信息
 * 返回int数组: [width, height]
 */
extern "C" JNIEXPORT jintArray JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeGetGridMapSize(
    JNIEnv *env, jclass clazz) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    jintArray result = env->NewIntArray(2);
    if (result == nullptr) {
        return nullptr;
    }
    
    jint size[2] = {0, 0};
    if (!g_lastGridMap.empty()) {
        size[0] = g_lastGridMap.cols;
        size[1] = g_lastGridMap.rows;
    }
    
    env->SetIntArrayRegion(result, 0, 2, size);
    return result;
}

/**
 * 保存地图到文件
 */
extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSaveGridMap(
    JNIEnv *env, jclass clazz, jstring filepath) {
    
    std::lock_guard<std::mutex> lock(g_viewerMutex);
    
    if (g_lastGridMapVisualization.empty()) {
        LOGE("No grid map to save");
        return JNI_FALSE;
    }
    
    const char* pathStr = env->GetStringUTFChars(filepath, nullptr);
    std::string path(pathStr);
    env->ReleaseStringUTFChars(filepath, pathStr);
    
    try {
        // 保存可视化地图
        cv::imwrite(path, g_lastGridMapVisualization);
        
        // 同时保存原始数据（PGM格式，常用于ROS）
        std::string dataPath = path.substr(0, path.find_last_of('.')) + "_data.pgm";
        cv::imwrite(dataPath, g_lastGridMap);
        
        LOGI("Grid map saved to: %s", path.c_str());
        return JNI_TRUE;
    } catch (const std::exception& e) {
        LOGE("Failed to save grid map: %s", e.what());
        return JNI_FALSE;
    }
}