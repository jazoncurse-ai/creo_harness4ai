# Creo 宏文件说明

本文档说明如何使用生成的 Creo 宏文件来创建真实的 3D 模型。

## 文件列表

### 宏文件
- `create_box.macro` - 创建 100 x 50 x 20 的箱体
- `create_cylinder.macro` - 创建直径 30、高度 40 的圆柱

### 说明文档
- `使用说明.txt` - 简要使用说明
- `在Creo中执行宏的步骤.md` - 详细步骤说明

## 快速开始

### 1. 启动 Creo Parametric
双击桌面图标启动 Creo

### 2. 执行宏
1. 工具 → 宏 → 录制新宏...
2. 浏览并选择宏文件（如 `create_box.macro`）
3. 点击"播放"

### 3. 查看模型
执行完成后，模型将自动显示在图形窗口中

## 宏文件内容示例

### create_box.macro
```
~ Command `ProCmdModelNew`;
~ Activate `new` `type` 1;
~ Activate `new` `OK`;
~ Command `ProCmdFtExtrude`;
~ Command `ProCmdSketRectangle` 1;
~ Command `ProCmdSketDone`;
~ Update `main_dlg_cur` `mod_dim_emb` `20`;
~ Activate `main_dlg_cur` `dashInst0.Done`;
```

## 常见问题

**Q: 宏无法执行？**
A: 检查 Creo 版本，确保与宏兼容

**Q: 模型未生成？**
A: 确认工作目录设置正确

**Q: 尺寸不正确？**
A: 编辑宏文件中的坐标值和尺寸值

## 技术支持

如有问题，请查看详细说明文档：
- `在Creo中执行宏的步骤.md`

---

*生成时间：2026-03-13*
