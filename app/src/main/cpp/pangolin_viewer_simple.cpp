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
#include <vector>
#include <mutex>
#include <cstdlib>

#define LOGI(...) ((void)__android_log_print(ANDROID_LOG_INFO, "SimpleViewer", __VA_ARGS__))
#define LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, "SimpleViewer", __VA_ARGS__))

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
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

// OpenGL handles
static GLuint gProgram = 0;
static GLuint gvPositionHandle;
static GLuint gvColorHandle;
static GLuint guMVPMatrixHandle;
static GLuint guPointSizeHandle;
static std::mutex g_viewerMutex;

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
                glDeleteShader(shader);
                shader = 0;
            }
        }
    }
    return shader;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeInitGL(JNIEnv *env, jclass clazz, 
                                                                  jint width, jint height) {
    LOGI("=== Initializing Simple 3D Viewer ===");
    LOGI("Screen dimensions: %d x %d", width, height);
    
    try {
        GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexShaderSource);
        if (!vertexShader) {
            LOGE("Failed to load vertex shader");
            return JNI_FALSE;
        }

        GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
        if (!fragmentShader) {
            LOGE("Failed to load fragment shader");
            return JNI_FALSE;
        }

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
                return JNI_FALSE;
            }
            
            // 获取attribute和uniform的位置
            gvPositionHandle = glGetAttribLocation(gProgram, "aPosition");
            gvColorHandle = glGetAttribLocation(gProgram, "aColor");
            guMVPMatrixHandle = glGetUniformLocation(gProgram, "uMVPMatrix");
            guPointSizeHandle = glGetUniformLocation(gProgram, "uPointSize");
            
            LOGI("Shader handles - Position: %d, Color: %d, MVP: %d, PointSize: %d", 
                 gvPositionHandle, gvColorHandle, guMVPMatrixHandle, guPointSizeHandle);
            
            // 设置视口
            glViewport(0, 0, width, height);
            
            // 启用混合以支持透明度
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            LOGI("Simple 3D viewer initialized successfully!");
            return JNI_TRUE;
        }
    } catch (...) {
        LOGE("Exception occurred during OpenGL initialization");
    }
    
    return JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeRenderFrame(JNIEnv *env, jclass clazz) {
    LOGI("=== Simple 3D render frame called ===");
    
    if (gProgram == 0) {
        LOGE("Shader program not initialized!");
        return;
    }

    std::lock_guard<std::mutex> lock(g_viewerMutex);

    // 清除缓冲区 - 明亮的蓝色背景
    glClearColor(0.2f, 0.2f, 0.8f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // 禁用深度测试
    glDisable(GL_DEPTH_TEST);
    
    glUseProgram(gProgram);

    // 简单的单位矩阵
    float mvpMatrix[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    glUniformMatrix4fv(guMVPMatrixHandle, 1, GL_FALSE, mvpMatrix);
    glUniform1f(guPointSizeHandle, 100.0f); // 超大点

    LOGI("Rendering 5 test points...");
    
    // 测试点 - 在屏幕中心附近
    std::vector<float> testVertices = {
        0.0f, 0.0f, 0.0f,     // 中心
        0.3f, 0.0f, 0.0f,     // 右
        -0.3f, 0.0f, 0.0f,    // 左
        0.0f, 0.3f, 0.0f,     // 上
        0.0f, -0.3f, 0.0f,    // 下
    };

    std::vector<float> testColors = {
        1.0f, 0.0f, 0.0f,     // 红
        0.0f, 1.0f, 0.0f,     // 绿
        0.0f, 0.0f, 1.0f,     // 蓝
        1.0f, 1.0f, 0.0f,     // 黄
        1.0f, 0.0f, 1.0f,     // 紫
    };

    // 设置顶点属性
    glEnableVertexAttribArray(gvPositionHandle);
    glEnableVertexAttribArray(gvColorHandle);
    
    glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, testVertices.data());
    glVertexAttribPointer(gvColorHandle, 3, GL_FLOAT, GL_FALSE, 0, testColors.data());

    // 绘制
    glDrawArrays(GL_POINTS, 0, 5);

    // 检查错误
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOGE("OpenGL error: %d", error);
    } else {
        LOGI("Successfully rendered 5 test points with 100px size");
    }

    glDisableVertexAttribArray(gvPositionHandle);
    glDisableVertexAttribArray(gvColorHandle);
    
    LOGI("=== Render frame completed ===");
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_ys_orbtest_PangolinViewerActivity_nativeSetSLAMSystem(JNIEnv *env, jclass clazz, jlong slamPtr) {
    LOGI("Simple viewer - SLAM pointer received: %ld", slamPtr);
    // 简化版本先不处理SLAM数据
}