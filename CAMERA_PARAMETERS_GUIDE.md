# 📷 相机参数配置指南

> ORB-SLAM2 相机标定参数完整说明 - 2025年10月12日

---

## 📍 相机参数文件位置

### 💾 配置文件路径

```
项目结构:
📁 ORB-SLAM2-based-AR-on-Android-master/
├── 📁 SLAM/
│   └── 📁 Calibration/
│       └── 📄 mi6.yaml  ← 🎯 相机参数配置文件
```

**实际使用路径** (Android 设备上):
```
/storage/emulated/0/SLAM/Calibration/mi6.yaml
```

**旧路径** (已废弃):
```
/sdcard/Download/SLAM/Calibration/mi6.yaml
```

---

## 📖 代码中的引用位置

### 1️⃣ **Java 层** - 文件路径声明

**文件**: `app/src/main/java/com/example/ys/orbtest/OrbTest.java`

**位置**: 第 148 行

```java
// 相机参数文件路径
String filepath = "/storage/emulated/0/SLAM/Calibration/mi6.yaml";

try {
    readFileOnLine(filepath);  // 读取配置文件 (当前为空实现)
} catch (Exception e) {
    e.printStackTrace();
}
```

**说明**:
- `readFileOnLine()` 函数目前是空实现，用于测试文件访问权限
- 实际的参数读取由 C++ 层的 ORB-SLAM2 系统完成

---

### 2️⃣ **C++ 层** - SLAM 系统初始化

**文件**: `app/src/main/cpp/native-lib.cpp`

**位置**: 第 71 行

```cpp
if(!SLAM)
{
    LOGI("First frame - SLAM system loading voc and calib data...");
    
    // 初始化 ORB-SLAM2 系统
    SLAM = new ORB_SLAM2::System(
        "/storage/emulated/0/SLAM/VOC/ORBvoc.bin",        // 词汇表文件
        "/storage/emulated/0/SLAM/Calibration/mi6.yaml",  // 🎯 相机参数文件
        ORB_SLAM2::System::MONOCULAR,                     // 单目模式
        false                                              // 不显示 Viewer
    );
    
    LOGI("SLAM system loaded voc and calib data.");
}
```

**说明**:
- ORB-SLAM2 系统在处理第一帧时自动加载相机参数
- 使用 OpenCV 的 `cv::FileStorage` 读取 YAML 文件
- 参数被加载到 `SLAM->mpTracker->mK` (内参矩阵) 和 `mDistCoef` (畸变系数)

---

### 3️⃣ **C++ 层** - 相机参数使用

**文件**: `app/src/main/cpp/native-lib.cpp`

**使用示例**:

```cpp
// 🔹 投影 3D 点到 2D 图像
cv::projectPoints(
    allmappoints,                  // 3D 地图点
    rVec, tVec,                    // 旋转和平移向量
    SLAM->mpTracker->mK,           // 🎯 相机内参矩阵 K
    SLAM->mpTracker->mDistCoef,    // 🎯 畸变系数
    projectedPoints                 // 输出: 投影后的 2D 点
);

// 🔹 相机到像素坐标转换 (自定义函数)
cv::Point2f Camera2Pixel(cv::Mat poseCamera, cv::Mat mk) {
    return cv::Point2f(
        poseCamera.at<float>(0,0) / poseCamera.at<float>(2,0) * mk.at<float>(0,0) + mk.at<float>(0,2),
        poseCamera.at<float>(1,0) / poseCamera.at<float>(2,0) * mk.at<float>(1,1) + mk.at<float>(1,2)
    );
}
```

**说明**:
- `mK`: 3x3 相机内参矩阵 (fx, fy, cx, cy)
- `mDistCoef`: 5x1 畸变系数向量 (k1, k2, p1, p2, k3)

---

## 🔧 相机参数详解

### 📄 `mi6.yaml` 文件内容

```yaml
%YAML:1.0

#--------------------------------------------------------------------------------------------
# Camera Parameters. Adjust them!
#--------------------------------------------------------------------------------------------

# Camera calibration and distortion parameters (OpenCV) 
Camera.fx: 752.277145      # 🎯 焦距 x (像素)
Camera.fy: 752.277145      # 🎯 焦距 y (像素)
Camera.cx: 403.000000      # 🎯 主点 x (像素)
Camera.cy: 301.500000      # 🎯 主点 y (像素)

Camera.k1: 0.000000        # 🎯 径向畸变系数 k1
Camera.k2: 0.000000        # 🎯 径向畸变系数 k2
Camera.p1: 0.000000        # 🎯 切向畸变系数 p1
Camera.p2: 0.000000        # 🎯 切向畸变系数 p2
Camera.k3: 1.000000        # 🎯 径向畸变系数 k3

# Camera frames per second 
Camera.fps: 30.0           # 帧率 (FPS)

# Color order of the images (0: BGR, 1: RGB. It is ignored if images are grayscale)
Camera.RGB: 1              # RGB 格式

#--------------------------------------------------------------------------------------------
# ORB Parameters
#--------------------------------------------------------------------------------------------

# ORB Extractor: Number of features per image
ORBextractor.nFeatures: 800             # 每帧提取特征点数量

# ORB Extractor: Scale factor between levels in the scale pyramid 	
ORBextractor.scaleFactor: 1.2           # 图像金字塔缩放因子

# ORB Extractor: Number of levels in the scale pyramid	
ORBextractor.nLevels: 8                 # 金字塔层数

# ORB Extractor: Fast threshold
ORBextractor.iniThFAST: 20              # FAST 角点检测初始阈值
ORBextractor.minThFAST: 7               # FAST 角点检测最小阈值

#--------------------------------------------------------------------------------------------
# Viewer Parameters
#--------------------------------------------------------------------------------------------
Viewer.KeyFrameSize: 0.05
Viewer.KeyFrameLineWidth: 1
Viewer.GraphLineWidth: 0.9
Viewer.PointSize: 2
Viewer.CameraSize: 0.08
Viewer.CameraLineWidth: 3
Viewer.ViewpointX: 0
Viewer.ViewpointY: -0.7
Viewer.ViewpointZ: -1.8
Viewer.ViewpointF: 500
```

---

## 📐 相机参数含义

### 🔹 内参 (Intrinsic Parameters)

相机内参矩阵 **K**:

```
     ┌          ┐
     │ fx  0  cx │
K =  │ 0  fy  cy │
     │ 0   0  1  │
     └          ┘
```

#### **fx, fy - 焦距 (Focal Length)**

```
定义:
• fx = F * mx  (F: 物理焦距, mx: x 方向像素尺寸)
• fy = F * my  (F: 物理焦距, my: y 方向像素尺寸)

当前值:
• fx = 752.277145 像素
• fy = 752.277145 像素
• fx = fy → 像素为方形

作用:
• 控制图像的缩放
• fx, fy 越大 → 视野越小 (放大效果)
• fx, fy 越小 → 视野越大 (广角效果)

如何获取:
✅ 相机标定 (推荐)
✅ 从手机规格计算:
   fx = 图像宽度 / (2 * tan(水平视角/2))
```

**示例计算**:
```
假设:
• 图像分辨率: 800 x 600
• 水平视角: 60°

计算:
fx = 400 / tan(30°) = 400 / 0.577 ≈ 693 像素
```

---

#### **cx, cy - 主点 (Principal Point)**

```
定义:
• 光轴与图像平面的交点坐标
• 理想情况: 图像中心点

当前值:
• cx = 403.000000 像素
• cy = 301.500000 像素

作用:
• 定义坐标系原点偏移
• 补偿光轴偏移 (透镜装配误差)

理想值:
• cx ≈ 图像宽度 / 2
• cy ≈ 图像高度 / 2

验证:
如果图像分辨率为 806 x 603:
• cx = 806/2 = 403 ✅
• cy = 603/2 = 301.5 ✅
```

---

### 🔹 畸变参数 (Distortion Coefficients)

```
畸变系数向量:
distCoef = [k1, k2, p1, p2, k3]
```

#### **径向畸变 (Radial Distortion)**

```
k1, k2, k3 - 径向畸变系数

作用:
• 修正广角镜头的"桶形畸变"或"枕形畸变"

公式:
x' = x * (1 + k1*r² + k2*r⁴ + k3*r⁶)
y' = y * (1 + k1*r² + k2*r⁴ + k3*r⁶)

其中 r² = x² + y²

当前值:
• k1 = 0.000000  → 无径向畸变
• k2 = 0.000000
• k3 = 1.000000  ⚠️ 异常值!

问题:
• k3 = 1.0 是不正常的!
• 通常 k3 ≈ 0 或很小的值
• 建议重新标定或设为 0
```

#### **切向畸变 (Tangential Distortion)**

```
p1, p2 - 切向畸变系数

作用:
• 修正透镜与图像平面不平行造成的畸变

公式:
x' = x + 2*p1*x*y + p2*(r² + 2*x²)
y' = y + p1*(r² + 2*y²) + 2*p2*x*y

当前值:
• p1 = 0.000000  → 无切向畸变
• p2 = 0.000000
```

---

## ⚠️ 当前配置的问题

### 🚨 问题 1: k3 = 1.0 异常

```yaml
Camera.k3: 1.000000  # ❌ 错误!
```

**问题**:
- `k3` 通常应该接近 0
- `k3 = 1.0` 会导致严重的图像扭曲
- 可能是配置错误或默认值

**建议**:
```yaml
Camera.k3: 0.000000  # ✅ 修正
```

---

### 🚨 问题 2: 所有畸变系数为 0

```yaml
Camera.k1: 0.000000
Camera.k2: 0.000000
Camera.p1: 0.000000
Camera.p2: 0.000000
```

**说明**:
- 假设无畸变 (理想相机模型)
- 实际手机相机**都有畸变**
- 未标定会影响 SLAM 精度

**影响**:
```
无畸变标定:
1. 特征点匹配精度下降
2. 三角测量误差增大
3. 地图扭曲 (2D 图变形)
4. 尺度漂移加剧
```

**建议**: 
进行相机标定获取真实畸变参数

---

## 🔍 如何获取你的相机参数

### 方法 1: 使用 OpenCV 标定 (推荐)

#### 📱 **Android 标定 App**

1. **下载标定 App**:
   - OpenCamera (Google Play)
   - Camera Calibration (GitHub)

2. **打印棋盘格标定板**:
   ```
   推荐尺寸: 8x6 或 9x7
   方格大小: 2.5cm x 2.5cm
   ```

3. **拍摄标定图片**:
   ```
   要求:
   • 20-30 张不同角度的照片
   • 棋盘格占据画面 30-80%
   • 包含倾斜、旋转、边缘位置
   ```

4. **运行标定程序**:
   ```python
   import cv2
   import numpy as np
   import glob
   
   # 棋盘格内角点数量 (列 x 行)
   CHECKERBOARD = (8, 6)
   
   # 准备对象点 (0,0,0), (1,0,0), (2,0,0) ...
   objp = np.zeros((CHECKERBOARD[0] * CHECKERBOARD[1], 3), np.float32)
   objp[:, :2] = np.mgrid[0:CHECKERBOARD[0], 0:CHECKERBOARD[1]].T.reshape(-1, 2)
   
   objpoints = []  # 3D 点
   imgpoints = []  # 2D 点
   
   images = glob.glob('calibration_images/*.jpg')
   
   for fname in images:
       img = cv2.imread(fname)
       gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
       
       # 查找棋盘格角点
       ret, corners = cv2.findChessboardCorners(gray, CHECKERBOARD, None)
       
       if ret:
           objpoints.append(objp)
           imgpoints.append(corners)
   
   # 标定
   ret, mtx, dist, rvecs, tvecs = cv2.calibrateCamera(
       objpoints, imgpoints, gray.shape[::-1], None, None
   )
   
   # 输出结果
   print("Camera Matrix:")
   print(mtx)
   print("\nDistortion Coefficients:")
   print(dist)
   
   # 转换为 YAML 格式
   print("\n--- YAML 格式 ---")
   print(f"Camera.fx: {mtx[0, 0]:.6f}")
   print(f"Camera.fy: {mtx[1, 1]:.6f}")
   print(f"Camera.cx: {mtx[0, 2]:.6f}")
   print(f"Camera.cy: {mtx[1, 2]:.6f}")
   print(f"Camera.k1: {dist[0, 0]:.6f}")
   print(f"Camera.k2: {dist[0, 1]:.6f}")
   print(f"Camera.p1: {dist[0, 2]:.6f}")
   print(f"Camera.p2: {dist[0, 3]:.6f}")
   print(f"Camera.k3: {dist[0, 4]:.6f}")
   ```

---

### 方法 2: 从手机规格估算

#### 📐 **粗略计算**

```python
import math

# 手机参数 (需要查手机规格)
image_width = 800          # 图像宽度 (像素)
image_height = 600         # 图像高度 (像素)
sensor_width = 5.76        # 传感器宽度 (mm) - 查手机规格
focal_length = 4.0         # 镜头焦距 (mm) - 查手机规格

# 计算
fx = focal_length * image_width / sensor_width
fy = fx  # 假设像素为方形
cx = image_width / 2
cy = image_height / 2

print(f"Camera.fx: {fx:.6f}")
print(f"Camera.fy: {fy:.6f}")
print(f"Camera.cx: {cx:.6f}")
print(f"Camera.cy: {cy:.6f}")
```

**示例: 小米 6**
```
规格:
• 传感器: 1/2.55" (约 5.76mm)
• 焦距: 4.0mm
• 图像: 800x600

计算:
fx = 4.0 * 800 / 5.76 ≈ 555 像素
```

**注意**: 这种方法**不准确**，仅用于初始测试!

---

### 方法 3: 使用在线工具

#### 🌐 **Camera Calibration Online**

1. 访问: https://calib.io/ (示例网站)
2. 上传标定图片
3. 自动计算参数
4. 下载 YAML 文件

---

## 🛠️ 如何修改相机参数

### 步骤 1: 编辑 YAML 文件

**位置**: `SLAM/Calibration/mi6.yaml`

```yaml
# 修改内参
Camera.fx: 新的_fx_值
Camera.fy: 新的_fy_值
Camera.cx: 新的_cx_值
Camera.cy: 新的_cy_值

# 修改畸变
Camera.k1: 新的_k1_值
Camera.k2: 新的_k2_值
Camera.p1: 新的_p1_值
Camera.p2: 新的_p2_值
Camera.k3: 新的_k3_值  # 通常为 0!
```

---

### 步骤 2: 推送到 Android 设备

```powershell
# 连接手机

# 推送更新的 YAML 文件
adb push "SLAM\Calibration\mi6.yaml" "/storage/emulated/0/SLAM/Calibration/mi6.yaml"

# 验证文件
adb shell cat "/storage/emulated/0/SLAM/Calibration/mi6.yaml"
```

---

### 步骤 3: 重启 App

```
1. 完全关闭 App (后台也关闭)
2. 重新打开 App
3. SLAM 系统会重新加载参数
```

**或者强制清除缓存**:
```powershell
adb shell pm clear com.example.ys.orbtest
```

---

## 📊 参数对 2D 地图的影响

### 🔹 焦距 (fx, fy) 的影响

```
fx, fy 过大:
┌────────┐
│  □□□   │  ← 视野小,扫描不完整
│  □□□   │     特征点少
└────────┘     地图扭曲

fx, fy 过小:
┌────────┐
│□□□□□□□│  ← 视野大,畸变严重
│□□□□□□□│     边缘模糊
└────────┘     特征匹配难

fx, fy 正确:
┌────────┐
│ □□□□□ │  ← 视野适中
│ □□□□□ │     特征清晰
└────────┘     地图准确
```

---

### 🔹 主点 (cx, cy) 的影响

```
cx, cy 错误:
    ↑
    │  ╱  ← 坐标系偏移
    │ ╱      图像扭曲
────┼───→   地图变形
    │
    
cx, cy 正确:
    ↑
    │
    │
────┼───→  ← 坐标系居中
    │         地图对称
```

---

### 🔹 畸变系数的影响

```
无畸变校正:
┌─────────┐        ┌─────────┐
│    □    │  →     │   ○○    │  ← 方形变圆形!
│    □    │        │  ○  ○   │     直线变曲线
│    □    │        │   ○○    │     2D 图扭曲
└─────────┘        └─────────┘

有畸变校正:
┌─────────┐        ┌─────────┐
│    □    │  →     │    □    │  ← 形状准确
│    □    │        │    □    │     直线保持
│    □    │        │    □    │     2D 图正确
└─────────┘        └─────────┘
```

---

## 🎯 推荐配置

### 🔹 小米 6 (Mi 6) - 参考配置

```yaml
# 📷 相机内参 (需要标定)
Camera.fx: 752.277145    # 或根据标定结果调整
Camera.fy: 752.277145
Camera.cx: 403.000000    # 图像宽度的一半
Camera.cy: 301.500000    # 图像高度的一半

# 🔧 畸变参数 (建议标定获取)
Camera.k1: -0.034     # 示例: 轻微桶形畸变
Camera.k2: 0.012      # 示例
Camera.p1: 0.001      # 示例
Camera.p2: -0.002     # 示例
Camera.k3: 0.000      # ✅ 修正为 0!

# ⚙️ 其他参数
Camera.fps: 30.0
Camera.RGB: 1
```

---

### 🔹 通用手机 - 默认配置

```yaml
# 如果无法标定,使用经验值
Camera.fx: 500.0      # 适中焦距
Camera.fy: 500.0
Camera.cx: 400.0      # 假设 800x600 图像
Camera.cy: 300.0

# 无畸变 (理想相机)
Camera.k1: 0.0
Camera.k2: 0.0
Camera.p1: 0.0
Camera.p2: 0.0
Camera.k3: 0.0        # ✅ 必须为 0!

Camera.fps: 30.0
Camera.RGB: 1
```

---

## 📝 总结

### 🎯 关键点

1. **配置文件位置**:
   ```
   /storage/emulated/0/SLAM/Calibration/mi6.yaml
   ```

2. **代码引用**:
   ```
   Java:  OrbTest.java (第 148 行)
   C++:   native-lib.cpp (第 71 行)
   使用:  SLAM->mpTracker->mK (内参矩阵)
         SLAM->mpTracker->mDistCoef (畸变系数)
   ```

3. **必须修正**:
   ```yaml
   Camera.k3: 0.000000  # 从 1.0 改为 0.0!
   ```

4. **建议操作**:
   ```
   ✅ 使用 OpenCV 进行相机标定
   ✅ 获取真实的内参和畸变系数
   ✅ 更新 mi6.yaml 文件
   ✅ 推送到设备并重启 App
   ```

5. **参数影响**:
   ```
   准确的相机参数 → SLAM 精度提升 → 2D 地图更准确
   ```

---

## 🚀 下一步

1. **立即修复 k3 参数**:
   ```yaml
   Camera.k3: 0.000000
   ```

2. **可选: 进行相机标定**:
   - 获取真实参数
   - 显著提升 SLAM 精度

3. **测试效果**:
   - 扫描方形环境
   - 查看 2D 地图是否改善

**需要我帮你修复 k3 参数或进行相机标定吗?** 📷

