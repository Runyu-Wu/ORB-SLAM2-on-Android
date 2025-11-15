# ⚡ 帧率优化 - 快速操作指南

> 从 6-7 FPS 提升到 15-20 FPS - 3 分钟完成

---

## ✅ 已完成的优化

### 📝 修改的文件

**文件**: `SLAM/Calibration/honor70.yaml`

### 🔧 优化内容

| 参数 | 原值 | 新值 | 说明 |
|------|------|------|------|
| **ORBextractor.nFeatures** | 1200 | **600** ✅ | 特征点减少 50% |
| **ORBextractor.nLevels** | 8 | **6** ✅ | 金字塔层数减少 |
| **ORBextractor.iniThFAST** | 20 | **25** ✅ | 提高 FAST 阈值 |
| **ORBextractor.minThFAST** | 7 | **10** ✅ | 提高最小阈值 |

### 📊 预期效果

```
优化前: 6-7 FPS ❌
优化后: 15-20 FPS ✅ (提升 2-3 倍!)

SLAM 质量: 良好 ✅
适用场景: 室内环境、平面跟踪
```

---

## 🚀 接下来的 3 个步骤

### 步骤 1: 推送文件到手机 (30 秒)

```powershell
# 确保手机已连接
adb devices

# 推送优化后的配置文件
adb push "SLAM\Calibration\honor70.yaml" "/storage/emulated/0/SLAM/Calibration/honor70.yaml"

# 验证文件已更新
adb shell cat "/storage/emulated/0/SLAM/Calibration/honor70.yaml" | Select-String "nFeatures"
```

**预期输出**:
```
ORBextractor.nFeatures: 600    # ✅ 看到 600 说明成功
```

---

### 步骤 2: 清除 App 缓存 (10 秒)

**重要！** SLAM 系统会缓存配置，必须清除：

```powershell
# 清除应用数据
adb shell pm clear com.example.ys.orbtest
```

**预期输出**:
```
Success
```

---

### 步骤 3: 启动 App 并测试 (1 分钟)

1. **打开 App**
2. **查看左上角 FPS 显示**
   ```
   应该看到: 📊 15-20 FPS ✅
   ```
3. **测试 SLAM 功能**:
   - 特征点检测正常
   - 跟踪稳定
   - 3D/2D 地图生成正常

---

## 📱 实际操作命令

### 一键执行脚本

复制以下命令到 PowerShell：

```powershell
# 1. 推送文件
Write-Host "📤 推送优化配置..." -ForegroundColor Cyan
adb push "SLAM\Calibration\honor70.yaml" "/storage/emulated/0/SLAM/Calibration/honor70.yaml"

# 2. 验证
Write-Host "`n🔍 验证文件..." -ForegroundColor Cyan
adb shell cat "/storage/emulated/0/SLAM/Calibration/honor70.yaml" | Select-String "nFeatures"

# 3. 清除缓存
Write-Host "`n🧹 清除 App 缓存..." -ForegroundColor Cyan
adb shell pm clear com.example.ys.orbtest

Write-Host "`n✅ 完成! 现在启动 App 测试 FPS" -ForegroundColor Green
```

---

## 🔍 验证优化效果

### 检查项目

- [ ] **推送文件成功** (看到 "1 file pushed")
- [ ] **文件内容正确** (nFeatures: 600)
- [ ] **清除缓存成功** (看到 "Success")
- [ ] **App 启动正常**
- [ ] **FPS 显示在 15-20** ✅

---

## 📊 效果对比

### 优化前
```
帧率: 6-7 FPS
特征点: 1200
金字塔: 8 层
处理时间: ~150ms/帧
```

### 优化后
```
帧率: 15-20 FPS ✅
特征点: 600 (-50%)
金字塔: 6 层 (-25%)
处理时间: ~50-65ms/帧
```

---

## ⚠️ 如果效果不理想

### 问题 1: 帧率没有提升

**检查**:
```powershell
# 确认文件已更新
adb shell cat "/storage/emulated/0/SLAM/Calibration/honor70.yaml" | Select-String "nFeatures|nLevels"

# 应该看到:
# ORBextractor.nFeatures: 600
# ORBextractor.nLevels: 6
```

**解决**:
```powershell
# 重新推送
adb push "SLAM\Calibration\honor70.yaml" "/storage/emulated/0/SLAM/Calibration/honor70.yaml"

# 重新清除缓存
adb shell pm clear com.example.ys.orbtest

# 重启手机 (最后的办法)
adb reboot
```

---

### 问题 2: SLAM 跟踪不稳定

**症状**: 频繁丢失跟踪

**解决**: 增加特征点

编辑 `honor70.yaml`:
```yaml
ORBextractor.nFeatures: 800    # 从 600 改为 800
```

重新推送并清除缓存。

---

### 问题 3: 仍然只有 10-12 FPS

**更激进的优化** - 方案 B (降低分辨率):

编辑 `honor70.yaml`:
```yaml
# 降低分辨率到 480x360
Camera.width: 480
Camera.height: 360
Camera.fx: 461.66      # 615.54 * 0.75
Camera.fy: 344.72      # 459.62 * 0.75
Camera.cx: 229.31      # 305.74 * 0.75
Camera.cy: 186.02      # 248.02 * 0.75

# 进一步减少特征点
ORBextractor.nFeatures: 500
ORBextractor.nLevels: 5
```

**预期**: 20-25 FPS

---

## 🎯 成功标准

### ✅ 优化成功的标志

```
1. FPS 显示 15+ ✅
2. 特征点检测正常 ✅
3. SLAM 跟踪稳定 ✅
4. 3D 地图清晰 ✅
5. 2D 地图正常生成 ✅
```

---

## 📚 更多优化选项

如果需要更高帧率，参考:
- **FPS_OPTIMIZATION.md** - 完整优化指南
- **方案 B**: 降低分辨率 (20-25 FPS)
- **方案 C**: 极限优化 (25-30 FPS)

---

## 🆘 需要帮助

### 查看日志
```powershell
# 实时查看 FPS
adb logcat | Select-String "FPS|fps"

# 查看 SLAM 状态
adb logcat | Select-String "SLAM|Track"
```

### 常见问题
- 配置文件位置错误 → 检查路径
- 缓存未清除 → 重新清除
- 手机性能限制 → 尝试方案 C (极限优化)

---

## 📝 优化记录

```
日期: 2025-10-12
优化方案: 方案 A (平衡型)
修改参数:
  - nFeatures: 1200 → 600
  - nLevels: 8 → 6
  - iniThFAST: 20 → 25
  - minThFAST: 7 → 10

预期提升: 2-3 倍
目标 FPS: 15-20
```

---

## 🚀 现在开始

**复制以下命令到 PowerShell 执行**:

```powershell
# 一键优化
adb push "SLAM\Calibration\honor70.yaml" "/storage/emulated/0/SLAM/Calibration/honor70.yaml"; adb shell pm clear com.example.ys.orbtest; Write-Host "✅ 完成! 启动 App 测试" -ForegroundColor Green
```

**然后启动 App，查看左上角 FPS！** 📊

---

**祝你优化成功！帧率提升到 15-20 FPS！** 🎉
