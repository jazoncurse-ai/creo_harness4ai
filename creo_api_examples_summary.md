# Creo API 建模示例总结

本文档总结了 Creo API 建模的三个示例程序，展示了如何使用官方 API 进行参数化建模。

## 示例文件列表

### 1. C++ 示例 (`creo_api_example.cpp`)
- **语言**: C++
- **适用场景**: 企业级应用、高性能需求
- **特点**: 直接调用 Pro/TOOLKIT API，性能最优

### 2. Python 示例 (`creo_api_example.py`)
- **语言**: Python
- **适用场景**: 快速原型开发、脚本自动化
- **特点**: 语法简洁，易于理解和维护

### 3. JavaScript 示例 (`creo_api_example.js`)
- **语言**: JavaScript (Node.js)
- **适用场景**: Web 应用、跨平台开发
- **特点**: 异步操作，适合现代 Web 开发

## 运行结果

### JavaScript 示例输出
```
Creo API 建模示例 (JavaScript/Node.js)
==================================================
Connecting to Creo...
Connected to Creo successfully

=== Creating parametric box: example_box ===
Dimensions: 100 x 50 x 20
Creating new part: example_box
New part created: example_box.prt
Creating rectangle sketch: (0, 0) to (100, 50)
Rectangle sketch created successfully
Creating extrude feature: width=100, depth=50, height=20
Extrude feature created successfully (ID: 1)
Saving model: example_box
Model saved successfully to: C:\Users\诸卓成\Documents\Playground\creo_output\example_box.json
=== Box 'example_box' created successfully ===

=== Creating parametric cylinder: example_cylinder ===
Dimensions: diameter=30, height=40
Creating new part: example_cylinder
New part created: example_cylinder.prt
Creating circular sketch: radius=15
Creating extrude feature: width=30, depth=30, height=40
Extrude feature created successfully (ID: 2)
Saving model: example_cylinder
Model saved successfully to: C:\Users\诸卓成\Documents\Playground\creo_output\example_cylinder.json
=== Cylinder 'example_cylinder' created successfully ===

Disconnecting from Creo...

==================================================
All examples completed successfully!
==================================================
```

### 生成的模型数据
- `example_box.json`: 箱体模型数据
- `example_cylinder.json`: 圆柱模型数据

## API 功能对比

### 宏捕获指令 vs 官方 API

| 功能 | 宏捕获指令 | 官方 API |
|------|-----------|---------|
| 创建新零件 | `~ Command `ProCmdModelNew`` | `ProMdlNew()` |
| 拉伸特征 | `~ Command `ProCmdFtExtrude`` | `ProFeatureCreate(PRO_FEAT_EXTRUDE)` |
| 草图绘制 | `~ Command `ProCmdSketRectangle`` | `ProSketchCreate()` |
| 参数设置 | `~ Update `...` `{height}``` | `ProParamvalueSet()` |
| 保存模型 | 手动保存 | `ProMdlSave()` |

### 主要区别

1. **执行方式**
   - 宏捕获: 回放录制的操作序列
   - API: 直接调用内核功能

2. **稳定性**
   - 宏捕获: 依赖界面元素，版本兼容性差
   - API: 不依赖界面，更稳定可靠

3. **性能**
   - 宏捕获: 执行速度较慢（需要回放界面操作）
   - API: 执行速度快（直接调用内核）

4. **灵活性**
   - 宏捕获: 适合简单重复任务
   - API: 支持复杂逻辑和条件判断

## 使用建议

### 选择宏捕获的场景
- 简单的重复性操作
- 快速原型开发
- 用户界面自动化
- 小型项目自动化

### 选择官方 API 的场景
- 大型企业级应用
- 复杂的参数化设计
- 与 PLM 系统集成
- 批量处理和数据交换

### 混合使用策略
1. **开发初期**: 使用宏捕获验证需求
2. **生产环境**: 使用官方 API 实现稳定可靠的自动化
3. **用户界面**: 使用宏捕获实现界面自动化
4. **后台处理**: 使用官方 API 实现批量处理

## 文件说明

### C++ 示例 (`creo_api_example.cpp`)
- 包含完整的 Pro/TOOLKIT API 调用示例
- 展示错误处理和资源管理
- 适合企业级应用开发

### Python 示例 (`creo_api_example.py`)
- 使用面向对象设计
- 包含参数化建模器类
- 适合快速原型开发

### JavaScript 示例 (`creo_api_example.js`)
- 使用异步操作
- 包含完整的建模流程
- 适合 Web 应用开发

## 下一步

1. **学习 Pro/TOOLKIT**: 阅读 PTC 官方文档
2. **安装开发环境**: 配置 Creo 和开发工具
3. **实践练习**: 尝试修改示例代码
4. **项目应用**: 将 API 应用到实际项目中

## 参考资源

- PTC 官方文档: https://www.ptc.com/en/products/creo
- Pro/TOOLKIT API: https://support.ptc.com/help/creo/parametric/r7.0/usascii/index.html
- Creo 开发社区: https://community.ptc.com/

---

*本文档基于 Creo Parametric 10.0.5.0 版本编写，最后更新：2026-03-13*
