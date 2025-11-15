# ⚡ 帧率优化指南

> 从 6-7 FPS 提升到 15-30 FPS 的完整方案

---

## 🐛 问题现状

```
当前帧率: 6-7 FPS ❌
目标帧率: 15-30 FPS ✅
差距: 2-4 倍性能提升需求
```

---

## 🔍 性能瓶颈分析

### 主要性能消耗

```
SLAM 处理时间分布:
┌──────────────────────────────┐
│ ORB 特征提取    40-50%  ████████████
│ 特征匹配        20-30%  ████████
│ 位姿估计        15-20%  ████
│ 地图更新        10-15%  ███
│ 其他            5-10%   ██
└──────────────────────────────┘
```

### 当前配置分析

**Honor 70 配置** (honor70.yaml):
```yaml
Camera.width: 640          # 640x480 = 307,200 像素
Camera.height: 480
ORBextractor.nFeatures: 1200   # 🔴 较多特征点
ORBextractor.nLevels: 8        # 🔴 8 层金字塔
ORBextractor.iniThFAST: 20     # FAST 阈值
```

**问题**:
1. ✅ 分辨率合理 (640x480)
2. ❌ 特征点过多 (1200)
3. ❌ 金字塔层数多 (8 层)
4. ❌ 可能使用较高原始分辨率

---

## 🚀 优化方案

### 🎯 方案 1: 减少特征点数量 (推荐) ⭐⭐⭐⭐⭐

**原理**: 特征提取占用 40-50% 处理时间

**修改**: `SLAM/Calibration/honor70.yaml`

```yaml
# 修改前
ORBextractor.nFeatures: 1200   # 每帧提取 1200 个特征点

# 修改后 (推荐)
ORBextractor.nFeatures: 600    # 减少到 600 (提升 40-50%)
# 或
ORBextractor.nFeatures: 400    # 更激进 (提升 60-70%)
```

**效果预测**:
```
1200 → 600: 帧率从 6-7 FPS → 9-12 FPS
1200 → 400: 帧率从 6-7 FPS → 12-15 FPS
```

**影响**:
- ✅ 性能提升 40-70%
- ⚠️ SLAM 鲁棒性轻微下降
- ⚠️ 复杂场景跟踪可能变差

**使用建议**:
```
简单场景 (室内平面): 400 特征点
中等场景 (普通房间): 600 特征点
复杂场景 (户外杂乱): 800 特征点
```

---

### 🎯 方案 2: 降低图像分辨率 ⭐⭐⭐⭐⭐

**原理**: 图像大小直接影响处理速度

**选项 A: 降低到 480x360**

修改 `honor70.yaml`:
```yaml
# 修改前
Camera.width: 640
Camera.height: 480
Camera.fx: 615.54
Camera.fy: 459.62
Camera.cx: 305.74
Camera.cy: 248.02

# 修改后 (降低到 75%)
Camera.width: 480
Camera.height: 360
Camera.fx: 461.66      # 615.54 * 0.75
Camera.fy: 344.72      # 459.62 * 0.75
Camera.cx: 229.31      # 305.74 * 0.75
Camera.cy: 186.02      # 248.02 * 0.75
```

**选项 B: 降低到 320x240 (最激进)**

```yaml
Camera.width: 320
Camera.height: 240
Camera.fx: 307.77      # 615.54 * 0.5
Camera.fy: 229.81      # 459.62 * 0.5
Camera.cx: 152.87      # 305.74 * 0.5
Camera.cy: 124.01      # 248.02 * 0.5
```

**效果预测**:
```
640x480 → 480x360: 像素减少 44% → FPS 提升 50-70%
640x480 → 320x240: 像素减少 75% → FPS 提升 2-3 倍
```

**结果预测**:
```
当前: 640x480, 1200 特征, 6-7 FPS

优化后:
480x360, 600 特征 → 15-20 FPS ✅
320x240, 400 特征 → 20-30 FPS ✅✅
```

---

### 🎯 方案 3: 减少金字塔层数 ⭐⭐⭐⭐

**原理**: 每增加一层金字塔，计算量增加约 25%

**修改**: `honor70.yaml`

```yaml
# 修改前
ORBextractor.nLevels: 8        # 8 层金字塔

# 修改后
ORBextractor.nLevels: 6        # 减少到 6 层 (提升 15-20%)
# 或
ORBextractor.nLevels: 5        # 减少到 5 层 (提升 25-30%)
```

**效果**:
```
8 → 6 层: FPS 提升 15-20%
8 → 5 层: FPS 提升 25-30%
```

**影响**:
- ✅ 性能提升
- ⚠️ 对尺度变化的鲁棒性下降
- ⚠️ 不适合距离墙面远近变化大的场景

---

### 🎯 方案 4: 提高 FAST 阈值 ⭐⭐⭐

**原理**: 阈值越高，检测到的角点越少

**修改**: `honor70.yaml`

```yaml
# 修改前
ORBextractor.iniThFAST: 20
ORBextractor.minThFAST: 7

# 修改后
ORBextractor.iniThFAST: 30     # 提高初始阈值
ORBextractor.minThFAST: 15     # 提高最小阈值
```

**效果**:
- FPS 提升 10-15%
- 特征点质量提升 (更明显的角点)

---

### 🎯 方案 5: 跳帧处理 (不推荐) ⭐⭐

**原理**: 不处理每一帧

**实现**: 修改 `OrbTest.java`

```java
// 在 onCameraFrame 函数开头添加
private int frameCounter = 0;

public Mat onCameraFrame(CameraBridgeViewBase.CvCameraViewFrame inputFrame) {
    frameCounter++;
    
    // 每 2 帧处理一次 (跳过 50% 帧)
    if (frameCounter % 2 != 0) {
        return inputFrame.rgba();  // 直接返回，不处理
    }
    
    Mat rgb = inputFrame.rgba();
    float[] poseMatrix = CVTest(rgb.getNativeObjAddr());
    // ... 其余代码
}
```

**效果**:
- FPS 提升 1 倍
- ⚠️ SLAM 跟踪不连续
- ⚠️ 容易丢失跟踪

---

## 📊 优化组合方案

### 🥇 推荐方案 A: 平衡型 (目标 15-20 FPS)

**修改 honor70.yaml**:
```yaml
# 分辨率: 保持 640x480
Camera.width: 640
Camera.height: 480
Camera.fx: 615.54
Camera.fy: 459.62
Camera.cx: 305.74
Camera.cy: 248.02

# ORB 参数优化
ORBextractor.nFeatures: 600    # 减少 50% 特征点
ORBextractor.scaleFactor: 1.2
ORBextractor.nLevels: 6        # 减少到 6 层
ORBextractor.iniThFAST: 25     # 提高阈值
ORBextractor.minThFAST: 10
```

**预期效果**:
```
当前: 6-7 FPS
优化后: 15-20 FPS (提升 2-3 倍) ✅

SLAM 性能: 良好 ✅
适用场景: 室内环境、平面跟踪
```

---

### 🥈 推荐方案 B: 性能型 (目标 20-25 FPS)

**修改 honor70.yaml**:
```yaml
# 分辨率: 降低到 480x360
Camera.width: 480
Camera.height: 360
Camera.fx: 461.66      # 615.54 * 0.75
Camera.fy: 344.72      # 459.62 * 0.75
Camera.cx: 229.31      # 305.74 * 0.75
Camera.cy: 186.02      # 248.02 * 0.75

# 畸变参数不变
Camera.k1: -0.02662083
Camera.k2: 0.00349406
Camera.p1: 0.00030982
Camera.p2: 0.00058461
Camera.k3: -0.03382864

# ORB 参数优化
ORBextractor.nFeatures: 500    # 减少特征点
ORBextractor.scaleFactor: 1.2
ORBextractor.nLevels: 5        # 减少到 5 层
ORBextractor.iniThFAST: 30     # 提高阈值
ORBextractor.minThFAST: 12
```

**预期效果**:
```
当前: 6-7 FPS
优化后: 20-25 FPS (提升 3-4 倍) ✅✅

SLAM 性能: 中等 ⚠️
适用场景: 简单室内环境
```

---

### 🥉 推荐方案 C: 极速型 (目标 25-30 FPS)

**修改 honor70.yaml**:
```yaml
# 分辨率: 大幅降低到 320x240
Camera.width: 320
Camera.height: 240
Camera.fx: 307.77      # 615.54 * 0.5
Camera.fy: 229.81      # 459.62 * 0.5
Camera.cx: 152.87      # 305.74 * 0.5
Camera.cy: 124.01      # 248.02 * 0.5

# 畸变参数不变
Camera.k1: -0.02662083
Camera.k2: 0.00349406
Camera.p1: 0.00030982
Camera.p2: 0.00058461
Camera.k3: -0.03382864

# ORB 参数极限优化
ORBextractor.nFeatures: 400    # 最少特征点
ORBextractor.scaleFactor: 1.2
ORBextractor.nLevels: 4        # 最少层数
ORBextractor.iniThFAST: 35     # 高阈值
ORBextractor.minThFAST: 15
```

**预期效果**:
```
当前: 6-7 FPS
优化后: 25-30 FPS (提升 4-5 倍) ✅✅✅

SLAM 性能: 较弱 ⚠️⚠️
适用场景: 平坦环境、演示用途
注意: 图像质量降低，地图精度下降
```

---

## 🛠️ 实施步骤

### 步骤 1: 选择优化方案

**建议从方案 A 开始** (平衡型):

```powershell
# 编辑 honor70.yaml
code "SLAM\Calibration\honor70.yaml"
```

---

### 步骤 2: 修改 honor70.yaml

根据选择的方案修改参数。

**方案 A (平衡型)** - 推荐开始:
```yaml
ORBextractor.nFeatures: 600    # 从 1200 改为 600
ORBextractor.nLevels: 6        # 从 8 改为 6
ORBextractor.iniThFAST: 25     # 从 20 改为 25
ORBextractor.minThFAST: 10     # 从 7 改为 10
```

---

### 步骤 3: 推送更新文件

```powershell
# 推送到手机
adb push "SLAM\Calibration\honor70.yaml" "/storage/emulated/0/SLAM/Calibration/honor70.yaml"

# 验证
adb shell cat "/storage/emulated/0/SLAM/Calibration/honor70.yaml" | Select-String "nFeatures|nLevels"
```

---

### 步骤 4: 清除 App 数据并重新安装

```powershell
# 清除缓存 (重要!)
adb shell pm clear com.example.ys.orbtest

# 或重新安装
.\gradlew clean assembleDebug
adb install -r app\build\outputs\apk\debug\app-debug.apk
```

---

### 步骤 5: 测试帧率

```powershell
# 查看日志中的帧率
adb logcat | Select-String "FPS|fps|frame"
```

在 App 中查看左上角 FPS 显示。

---

### 步骤 6: 调优

如果效果不理想:

**帧率仍然低**:
```
→ 尝试方案 B (降低分辨率)
→ 或方案 C (极限优化)
```

**SLAM 跟踪不稳定**:
```
→ 增加特征点: 600 → 800
→ 增加金字塔层数: 6 → 7
→ 降低 FAST 阈值
```

---

## 🔧 代码层面优化 (高级)

### 优化 1: 禁用不必要的功能

**修改 native-lib.cpp**:

```cpp
// 注释掉调试日志 (减少 I/O)
// LOGI("Native Start");
// LOGI("new frame %f come here===============",ttrack);
// LOGI("Get Pose Use Time=%f\n",((double)end-start)/CLOCKS_PER_SEC);
```

---

### 优化 2: 减少 UI 更新频率

**修改 OrbTest.java**:

```java
// 每 5 帧更新一次 UI
private int uiUpdateCounter = 0;

public Mat onCameraFrame(CameraBridgeViewBase.CvCameraViewFrame inputFrame) {
    Mat rgb = inputFrame.rgba();
    float[] poseMatrix = CVTest(rgb.getNativeObjAddr());
    
    uiUpdateCounter++;
    if (uiUpdateCounter % 5 == 0) {  // 仅每 5 帧更新 UI
        int int_state = GetSLAMstate();
        // 更新 UI...
        uiUpdateCounter = 0;
    }
    
    return rgb;
}
```

---

### 优化 3: 使用 Release 模式编译

**修改 app/build.gradle**:

```gradle
android {
    buildTypes {
        release {
            minifyEnabled false
            proguardFiles getDefaultProguardFile('proguard-android-optimize.txt')
            
            // 🔥 添加优化标志
            ndk {
                abiFilters 'arm64-v8a'  // 只编译你手机的架构
            }
        }
    }
}
```

编译 Release 版本:
```powershell
.\gradlew assembleRelease
```

---

## 📊 性能对比表

| 配置方案 | 分辨率 | 特征点 | 金字塔 | 预期FPS | SLAM质量 | 推荐度 |
|---------|--------|--------|--------|---------|----------|--------|
| **当前配置** | 640x480 | 1200 | 8 | 6-7 | ⭐⭐⭐⭐⭐ | - |
| **方案A** | 640x480 | 600 | 6 | 15-20 | ⭐⭐⭐⭐ | ⭐⭐⭐⭐⭐ |
| **方案B** | 480x360 | 500 | 5 | 20-25 | ⭐⭐⭐ | ⭐⭐⭐⭐ |
| **方案C** | 320x240 | 400 | 4 | 25-30 | ⭐⭐ | ⭐⭐⭐ |

---

## 🎯 快速优化配置文件

### 🔥 立即使用: 方案 A (平衡型)

创建优化的 `honor70_optimized.yaml`:

```yaml
%YAML:1.0

#--------------------------------------------------------------------------------------------
# Camera Parameters for Honor 70 - OPTIMIZED for 15-20 FPS
#--------------------------------------------------------------------------------------------

# Camera calibration (640x480)
Camera.fx: 615.54
Camera.fy: 459.62
Camera.cx: 305.74
Camera.cy: 248.02

Camera.k1: -0.02662083
Camera.k2: 0.00349406
Camera.p1: 0.00030982
Camera.p2: 0.00058461
Camera.k3: -0.03382864

Camera.width: 640
Camera.height: 480

#--------------------------------------------------------------------------------------------
# ORB Parameters - OPTIMIZED
#--------------------------------------------------------------------------------------------
Camera.fps: 30.0
Camera.RGB: 1

ORBextractor.nFeatures: 600    # ✅ 减少 50% (从 1200)
ORBextractor.scaleFactor: 1.2
ORBextractor.nLevels: 6        # ✅ 减少到 6 层 (从 8)
ORBextractor.iniThFAST: 25     # ✅ 提高阈值 (从 20)
ORBextractor.minThFAST: 10     # ✅ 提高阈值 (从 7)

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

**保存为**: `SLAM/Calibration/honor70_optimized.yaml`

然后修改代码使用新文件，或直接覆盖 `honor70.yaml`。

---

## 🐛 故障排查

### 问题 1: 修改后仍然是 6-7 FPS

**可能原因**:
1. 文件未推送成功
2. App 未清除缓存
3. 使用了错误的配置文件

**解决方案**:
```powershell
# 1. 验证文件
adb shell cat "/storage/emulated/0/SLAM/Calibration/honor70.yaml" | Select-String "nFeatures"

# 应该看到: ORBextractor.nFeatures: 600

# 2. 清除 App
adb shell pm clear com.example.ys.orbtest

# 3. 重启手机 (可选但有效)
adb reboot
```

---

### 问题 2: SLAM 跟踪丢失频繁

**原因**: 优化过度，特征点太少

**解决方案**:
```yaml
# 增加特征点
ORBextractor.nFeatures: 800    # 从 600 增加到 800

# 降低 FAST 阈值
ORBextractor.iniThFAST: 20     # 从 25 降低到 20
```

---

### 问题 3: 帧率提升但图像模糊

**原因**: 分辨率降低过多

**解决方案**:
```yaml
# 使用中等分辨率
Camera.width: 480
Camera.height: 360

# 相应调整相机参数 (乘以 0.75)
```

---

## 📝 总结

### ✅ 推荐操作顺序

1. **先尝试方案 A** (平衡型)
   ```
   修改: nFeatures: 600, nLevels: 6
   预期: 15-20 FPS
   ```

2. **如果还不够快** → 方案 B (降低分辨率)
   ```
   修改: 480x360 分辨率
   预期: 20-25 FPS
   ```

3. **极限性能需求** → 方案 C (极速)
   ```
   修改: 320x240 分辨率
   预期: 25-30 FPS
   ```

---

### 🎯 关键参数影响

| 参数 | 当前值 | 推荐值 | FPS 提升 |
|------|--------|--------|----------|
| **nFeatures** | 1200 | 600 | +40% |
| **nLevels** | 8 | 6 | +15% |
| **iniThFAST** | 20 | 25 | +10% |
| **分辨率** | 640x480 | 480x360 | +50% |

---

### 💡 使用技巧

```
✅ 室内平面环境: 方案 A (600 特征, 6 层)
✅ 简单场景:     方案 B (480x360, 500 特征)
✅ 演示用途:     方案 C (320x240, 400 特征)

⚠️ 户外复杂场景: 保持 800+ 特征点
⚠️ 需要高精度:   使用 640x480 分辨率
```

---

**需要我帮你直接修改 honor70.yaml 文件吗？** 🚀

建议从**方案 A (平衡型)**开始！
