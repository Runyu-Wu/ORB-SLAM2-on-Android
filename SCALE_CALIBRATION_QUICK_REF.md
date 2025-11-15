# 📏 尺度校正快速参考

## ⚡ 快速开始 (3 步)

```
步骤 1: 测量相机高度
       📱 ← 手持高度
       │
       │  用卷尺测量
       │
       └─── 地面

步骤 2: 点击"尺度"按钮 (紫色)

步骤 3: 输入高度 → 点击"校正"
```

---

## 📐 常见高度参考

| 姿势 | 高度 |
|-----|------|
| 坐姿 | 0.7m |
| 站姿胸前 | 1.2m ⭐ 推荐 |
| 站姿眼睛 | 1.6m |

---

## ✅ 校正时机

| 时机 | 推荐度 |
|-----|--------|
| 初始化后 | ⭐⭐⭐ |
| 走完半圈后 | ⭐⭐⭐⭐ |
| 回到起点后 | ⭐⭐⭐⭐⭐ |

---

## 🎯 效果评估

| 校正因子 | 质量 |
|---------|------|
| 0.8 - 1.2 | ✅ 优秀 |
| 0.5 - 2.0 | ⚠️ 可接受 |
| < 0.5 或 > 2.0 | ❌ 需重新测量 |

---

## 🔧 故障排除

### 问题: 校正失败 (返回 -1)

**检查**:
```bash
adb logcat | grep "Scale calibration"
```

**原因**:
- SLAM 状态不正常 (不是 OK)
- 地图点数量 < 500
- 高度数据异常

**解决**:
1. 确保 SLAM 状态 = OK (2)
2. 采集更多数据
3. 查看日志详情

---

### 问题: 校正因子太大 (> 2.0)

**原因**:
- 测量高度错误
- SLAM 严重漂移

**解决**:
1. 重新测量高度
2. 在平坦地面测量
3. 考虑重新初始化 SLAM

---

## 📊 日志关键词

查看校正详情:
```bash
adb logcat | grep -E "Scale calibration|Scale Calibration"
```

**成功日志示例**:
```
Scale calibration completed:
   - Corrected 3824 map points
   - Scale factor: 1.847 (84.7% adjustment)
✅ Scale factor is reasonable
```

**失败日志示例**:
```
Scale calibration failed: No map points available
⚠️ Scale factor 3.234 is outside normal range [0.5, 2.0]
```

---

## 💡 专业技巧

### 技巧 1: 多次校正
在不同时刻校正 2-3 次,逐步消除漂移

### 技巧 2: 验证效果
校正后重新生成 2D 地图,检查覆盖范围

### 技巧 3: 配合慢速移动
校正后继续移动时保持 3cm/秒速度

---

## 🎯 期望效果

### 校正前
```
Point cloud bounds: X=[-0.4, 0.5], Z=[-0.5, 0.3]
Range: 0.9m x 0.8m  ← 太小!
Loop closure distance: 1.823m  ← 失败!
```

### 校正后 (因子 = 2.0)
```
Point cloud bounds: X=[-0.8, 1.0], Z=[-1.0, 0.6]
Range: 1.8m x 1.6m  ← 正常!
Loop closure distance: 0.234m  ← 成功!
```

---

## 📱 UI 按钮位置

```
3D 查看器右侧面板:

┌──────┐
│ 重置 │
├──────┤
│ 居中 │
├──────┤
│ 尺度 │ ← 点击这里! (紫色按钮 🟣)
├──────┤
│ 2D图 │
└──────┘
```

---

**更多详情**: 查看 [SCALE_CALIBRATION_GUIDE.md](SCALE_CALIBRATION_GUIDE.md)
