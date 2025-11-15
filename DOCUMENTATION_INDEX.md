# 📚 项目文档索引

> ORB-SLAM2 Android 项目完整文档导航 - 2025年10月12日

---

## 🎯 核心文档 (推荐阅读)

### 1️⃣ **项目说明**
- **README.md** - 项目介绍、环境配置、运行说明

### 2️⃣ **相机配置** ⭐
- **SWITCH_TO_HONOR70.md** - 如何切换到 Honor 70 相机参数
- **CAMERA_PARAMETERS_GUIDE.md** - 相机参数完整指南

### 3️⃣ **优化方案** ⭐
- **2D_MAP_OPTIMIZATION.md** - 2D 地图优化方案 (修复圆形问题)
- **SCALE_CALIBRATION_QUICK_REF.md** - 尺度校准快速参考

---

## 📖 历史文档 (可选参考)

### UI 优化相关
- **UI_IMPROVEMENTS.md** - UI 优化记录
- **LAYOUT_FIXES.md** - 布局修复详情
- **LAYOUT_COMPARISON.md** - 布局对比
- **SCROLLABLE_PANELS.md** - 滚动面板实现
- **SCROLL_UPDATE_SUMMARY.md** - 滚动更新摘要
- **WHERE_IS_2D_MAP_BUTTON.md** - 2D 按钮位置说明

---

## 🗂️ 文档分类

### 📱 相机与校准
```
CAMERA_PARAMETERS_GUIDE.md       [必读] 相机参数详解
SWITCH_TO_HONOR70.md             [必读] 切换 Honor 70 指南
SCALE_CALIBRATION_QUICK_REF.md   [推荐] 尺度校准参考
```

### 🗺️ 地图优化
```
2D_MAP_OPTIMIZATION.md           [必读] 2D 地图优化方案
```

### 🎨 UI 相关 (已完成的修改)
```
UI_IMPROVEMENTS.md               [参考] UI 改进记录
LAYOUT_FIXES.md                  [参考] 布局修复记录
LAYOUT_COMPARISON.md             [参考] 修复前后对比
SCROLLABLE_PANELS.md             [参考] 滚动功能说明
SCROLL_UPDATE_SUMMARY.md         [参考] 更新摘要
WHERE_IS_2D_MAP_BUTTON.md        [参考] 按钮位置
```

---

## 🚀 快速开始

### 新用户推荐阅读顺序

1. **README.md** - 了解项目基本信息
2. **SWITCH_TO_HONOR70.md** - 配置你的手机相机参数
3. **SCALE_CALIBRATION_QUICK_REF.md** - 学习尺度校准
4. **2D_MAP_OPTIMIZATION.md** - 改善 2D 地图质量

### 遇到问题时

- 相机参数问题 → **CAMERA_PARAMETERS_GUIDE.md**
- 2D 地图变形 → **2D_MAP_OPTIMIZATION.md**
- UI 布局问题 → **LAYOUT_FIXES.md**

---

## 📁 文档清理建议

### ✅ 保留 (6 个核心文档)
```
✓ README.md                      项目说明
✓ CAMERA_PARAMETERS_GUIDE.md     相机参数详解
✓ SWITCH_TO_HONOR70.md           Honor 70 配置
✓ 2D_MAP_OPTIMIZATION.md         2D 地图优化
✓ SCALE_CALIBRATION_QUICK_REF.md 尺度校准
✓ DOCUMENTATION_INDEX.md         本文档索引
```

### 📦 归档 (6 个历史文档)
可选择删除或移到 `docs/archive/` 目录:
```
• UI_IMPROVEMENTS.md             UI 改进已完成
• LAYOUT_FIXES.md                布局修复已完成
• LAYOUT_COMPARISON.md           对比已过时
• SCROLLABLE_PANELS.md           滚动功能已实现
• SCROLL_UPDATE_SUMMARY.md       更新摘要已过时
• WHERE_IS_2D_MAP_BUTTON.md      问题已解决
```

---

## 🔄 文档维护

### 文档更新时间
- README.md: 原始项目文档
- SCALE_CALIBRATION_QUICK_REF.md: 2025-10-05
- UI_IMPROVEMENTS.md: 2025-10-05
- LAYOUT_FIXES.md: 2025-10-05
- LAYOUT_COMPARISON.md: 2025-10-05
- SCROLLABLE_PANELS.md: 2025-10-05
- SCROLL_UPDATE_SUMMARY.md: 2025-10-05
- WHERE_IS_2D_MAP_BUTTON.md: 2025-10-05
- 2D_MAP_OPTIMIZATION.md: 2025-10-12
- CAMERA_PARAMETERS_GUIDE.md: 2025-10-12
- SWITCH_TO_HONOR70.md: 2025-10-12

### 文档状态
- ✅ **最新**: CAMERA_PARAMETERS_GUIDE.md, SWITCH_TO_HONOR70.md, 2D_MAP_OPTIMIZATION.md
- 📚 **稳定**: README.md, SCALE_CALIBRATION_QUICK_REF.md
- 📦 **历史**: UI_IMPROVEMENTS 等 6 个文档

---

## 💡 使用技巧

### 搜索文档内容
```powershell
# PowerShell 搜索
Select-String -Path "*.md" -Pattern "关键词"

# 查看所有文档大小
Get-ChildItem *.md | Select-Object Name, Length | Format-Table
```

### 快速跳转
- Ctrl+P 在 VS Code 中快速打开文档
- 使用文档内的目录链接跳转

---

## 📞 获取帮助

- 查看相应文档的末尾"总结"部分
- 参考代码注释和日志输出
- 查看 `2D_MAP_OPTIMIZATION.md` 的常见问题部分

---

**最后更新**: 2025-10-12
