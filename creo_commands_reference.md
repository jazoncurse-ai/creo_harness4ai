# Creo 操作指令集参考

本文档汇总了 Creo Parametric 中常用的命令和宏指令，基于现有的 `creo_mapkeys.json` 配置和 Creo 官方文档。

## 1. 常用 Creo 命令列表

### 1.1 文件操作命令
| 命令名称 | 命令代码 | 说明 |
|---------|---------|------|
| 新建 | `ProCmdModelNew` | 创建新模型 |
| 打开 | `ProCmdModelOpen` | 打开现有模型 |
| 保存 | `ProCmdModelSave` | 保存当前模型 |
| 另存为 | `ProCmdModelSaveAs` | 另存为其他格式 |
| 打印 | `ProCmdModelPrint` | 打印模型 |

### 1.2 草图命令
| 命令名称 | 命令代码 | 说明 |
|---------|---------|------|
| 草绘 | `ProCmdSket` | 进入草图模式 |
| 矩形 | `ProCmdSketRectangle` | 绘制矩形 |
| 圆 | `ProCmdSketCircle` | 绘制圆 |
| 圆弧 | `ProCmdSketArc` | 绘制圆弧 |
| 直线 | `ProCmdSketLine` | 绘制直线 |
| 完成 | `ProCmdSketDone` | 完成草图 |

### 1.3 特征创建命令
| 命令名称 | 命令代码 | 说明 |
|---------|---------|------|
| 拉伸 | `ProCmdFtExtrude` | 创建拉伸特征 |
| 旋转 | `ProCmdFtRevolve` | 创建旋转特征 |
| 扫描 | `ProCmdFtSweep` | 创建扫描特征 |
| 混合 | `ProCmdFtBlend` | 创建混合特征 |
| 孔 | `ProCmdFtHole` | 创建孔特征 |
| 倒角 | `ProCmdFtChamfer` | 创建倒角特征 |
| 圆角 | `ProCmdFtRound` | 创建圆角特征 |

### 1.4 视图操作命令
| 命令名称 | 命令代码 | 说明 |
|---------|---------|------|
| 重画 | `ProCmdViewRepaint` | 重画视图 |
| 旋转 | `ProCmdViewRotate` | 旋转视图 |
| 缩放 | `ProCmdViewZoom` | 缩放视图 |
| 平移 | `ProCmdViewPan` | 平移视图 |
| 标准视图 | `ProCmdViewStandard` | 标准视图 |

## 2. 现有宏指令集 (creo_mapkeys.json)

### 2.1 new_part - 新建零件
```javascript
{
  "description": "Create a new solid part using the default template.",
  "template": "~ Command `ProCmdModelNew`;\n~ Activate `new` `OK`",
  "automationLevel": "automatic"
}
```

**说明**：使用默认模板创建新的实体零件，完全自动化。

### 2.2 extrude_rectangle - 拉伸矩形
```javascript
{
  "description": "Block profile based on the recorded cfx flow.",
  "commandKey": "ProCmdFtExtrude",
  "template": "~ Activate `main_dlg_cur` `page_Model_control_btn` 1;\n~ Command `ProCmdFtExtrude` ;\n~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2`;\n~ Command `ProCmdSketRectangle`  1;\n~ LButtonArm `main_dlg_cur` `proe_win` 9 480 434 0 1 1618 924 1920 1200 776560;\n~ LButtonDisarm `main_dlg_cur` `proe_win` 9 480 434 0 0 1618 924 1920 1200 776650;\n~ LButtonArm `main_dlg_cur` `proe_win` 9 558 474 0 1 1618 924 1920 1200 777064;\n~ LButtonDisarm `main_dlg_cur` `proe_win` 9 558 474 0 0 1618 896 1920 1200 777475;\n~ Command `ProCmdSketDone` ;\n~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;\n~ Activate `main_dlg_cur` `mod_dim_emb`;\n~ Activate `main_dlg_cur` `dashInst0.Done`;",
  "automationLevel": "partial",
  "mapkeyName": "cfx",
  "notes": [
    "This sequence reuses the recorded rectangle drag from your workstation.",
    "Height is parameterized, but width and depth still come from the fixed sketch drag."
  ]
}
```

**说明**：基于记录的 cfx 流创建矩形拉伸特征，部分自动化（高度可参数化）。

### 2.3 extrude_circle - 拉伸圆柱
```javascript
{
  "description": "Cylinder automation has not been recorded yet.",
  "template": "",
  "automationLevel": "missing",
  "notes": [
    "Record a cylinder macro before enabling this shape."
  ]
}
```

**说明**：圆柱自动化尚未录制，需要先录制圆柱宏。

## 3. Creo 命令语法格式

Creo 的宏指令使用特定的语法格式：

### 3.1 基本命令格式
```
~ Command `CommandName` ;
```
示例：`~ Command `ProCmdFtExtrude` ;`

### 3.2 激活按钮格式
```
~ Activate `DialogName` `ButtonName` ;
```
示例：`~ Activate `main_dlg_cur` `dashInst0.Done` ;`

### 3.3 选择格式
```
~ Select `DialogName` `TreeName` 1 `ItemID` ;
```
示例：`~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2` ;`

### 3.4 鼠标操作格式
```
~ LButtonArm `DialogName` `WindowName` 9 x y 0 1 ... ;
~ LButtonDisarm `DialogName` `WindowName` 9 x y 0 0 ... ;
```

### 3.5 更新参数格式
```
~ Update `DialogName` `ParameterName` `{value}` ;
```
示例：`~ Update `main_dlg_cur` `mod_dim_emb` `{height}` ;`

## 4. 常用宏指令示例

### 4.1 创建圆柱体
```javascript
{
  "description": "Create a cylinder using extrude command.",
  "template": "~ Command `ProCmdFtExtrude` ;\n~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2` ;\n~ Command `ProCmdSketCircle` 1 ;\n~ LButtonArm `main_dlg_cur` `proe_win` 9 500 400 0 1 ... ;\n~ LButtonDisarm `main_dlg_cur` `proe_win` 9 500 400 0 0 ... ;\n~ Command `ProCmdSketDone` ;\n~ Update `main_dlg_cur` `mod_dim_emb` `{height}` ;\n~ Activate `main_dlg_cur` `dashInst0.Done` ;",
  "automationLevel": "partial"
}
```

### 4.2 创建旋转特征
```javascript
{
  "description": "Create a revolve feature.",
  "template": "~ Command `ProCmdFtRevolve` ;\n~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2` ;\n~ Command `ProCmdSketLine` 1 ;\n~ Command `ProCmdSketDone` ;\n~ Update `main_dlg_cur` `mod_dim_emb` `{angle}` ;\n~ Activate `main_dlg_cur` `dashInst0.Done` ;",
  "automationLevel": "partial"
}
```

### 4.3 创建孔特征
```javascript
{
  "description": "Create a hole feature.",
  "template": "~ Command `ProCmdFtHole` ;\n~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2` ;\n~ Update `main_dlg_cur` `mod_dim_emb` `{diameter}` ;\n~ Activate `main_dlg_cur` `dashInst0.Done` ;",
  "automationLevel": "partial"
}
```

## 5. 模板绑定系统

### 5.1 块特征绑定 (Block)
```javascript
{
  "description": "Bind an existing block extrude feature to width/depth/height dimensions.",
  "featureId": "",
  "featureName": "",
  "dimensions": {
    "width": "",
    "depth": "",
    "height": ""
  }
}
```

### 5.2 圆柱特征绑定 (Cylinder)
```javascript
{
  "description": "Bind an existing cylinder extrude/revolve feature to diameter/height dimensions.",
  "featureId": "",
  "featureName": "",
  "dimensions": {
    "diameter": "",
    "height": ""
  }
}
```

## 6. 使用说明

### 6.1 运行宏指令
1. 在 Creo 中打开宏录制功能
2. 执行所需操作
3. 停止录制并保存宏
4. 将宏添加到 `creo_mapkeys.json` 配置文件中

### 6.2 自动化级别说明
- **automatic**: 完全自动化，无需人工干预
- **partial**: 部分自动化，需要人工输入某些参数
- **missing**: 尚未录制，需要先录制宏

### 6.3 参数化说明
- 使用 `{parameterName}` 语法定义可变参数
- 在运行时可以动态输入参数值
- 支持宽度、深度、高度、直径、角度等常见参数

## 7. 参考资源

- Creo 官方文档：https://www.ptc.com/en/products/creo
- Creo API 文档：https://support.ptc.com/help/creo/parametric/r7.0/usascii/index.html#page/parametric/programming/creo_api_overview.html
- Creo Mapkeys 指南：https://www.ptc.com/en/support/article/CS153253

---

*本文档基于 Creo Parametric 10.0.5.0 版本编写，最后更新：2026-03-13*
