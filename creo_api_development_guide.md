# Creo API 开发指南

本文档说明如何使用 Creo 的官方 API 来创建真实的 3D 模型。

## 为什么不能直接用 JavaScript API？

### Creo API 的限制
1. **官方 API 主要支持 C/C++**: Creo 的 Pro/TOOLKIT 主要使用 C/C++
2. **JavaScript API 有限**: Creo 没有官方的 JavaScript API
3. **需要编译**: C++ 代码需要编译成 DLL，在 Creo 中加载

## 解决方案

### 方案 1: 使用 C++ Pro/TOOLKIT (推荐)
- **优点**: 官方支持，功能完整，性能最佳
- **缺点**: 需要编译，学习曲线较陡

### 方案 2: 使用 Python + ctypes
- **优点**: 语法简单，开发快速
- **缺点**: 需要处理 DLL 调用，功能有限

### 方案 3: 使用宏 + 脚本
- **优点**: 无需编译，快速原型
- **缺点**: 依赖界面，稳定性差

## 方案 1: C++ Pro/TOOLKIT 开发

### 步骤 1: 安装开发环境
1. 安装 Creo Parametric
2. 安装 Visual Studio (推荐 2019+)
3. 配置 Pro/TOOLKIT 路径

### 步骤 2: 创建项目
1. 新建 C++ DLL 项目
2. 添加 Pro/TOOLKIT 包含文件
3. 配置库路径

### 步骤 3: 编写代码
参考 `creo_api_real.cpp` 示例

### 步骤 4: 编译
1. 配置编译选项
2. 编译生成 DLL
3. 复制到 Creo 插件目录

### 步骤 5: 在 Creo 中加载
1. 启动 Creo
2. 工具 → 辅助应用程序
3. 加载编译的 DLL
4. 执行应用程序

## 方案 2: Python + ctypes 开发

### 步骤 1: 安装 Python
1. 下载 Python 3.7+
2. 安装 ctypes 库（内置）

### 步骤 2: 配置 Creo DLL 路径
```python
CREO_DLL_PATH = r"C:\PTC\Creo 10.0.0.0\Common Files\protoolkit\i486_nt\obj\protoolkit.dll"
```

### 步骤 3: 编写 Python 代码
参考 `creo_api_python.py` 示例

### 步骤 4: 运行脚本
```bash
python creo_api_python.py
```

## 方案 3: 宏 + 脚本 (快速原型)

### 步骤 1: 生成宏文件
使用 `creo_real_macro.js` 生成宏文件

### 步骤 2: 在 Creo 中执行宏
1. 工具 → 宏 → 录制新宏...
2. 选择宏文件
3. 点击播放

### 步骤 3: 查看生成的模型
模型将自动显示在图形窗口中

## 对比总结

| 方案 | 优点 | 缺点 | 适用场景 |
|------|------|------|----------|
| C++ Pro/TOOLKIT | 官方支持，功能完整，性能最佳 | 需要编译，学习曲线陡 | 企业级应用 |
| Python + ctypes | 语法简单，开发快速 | 功能有限，需要处理 DLL | 快速原型 |
| 宏 + 脚本 | 无需编译，快速实现 | 依赖界面，稳定性差 | 简单自动化 |

## 推荐方案

### 对于初学者
1. **先用宏 + 脚本**快速验证想法
2. **学习 Python + ctypes**进行简单自动化
3. **最终使用 C++ Pro/TOOLKIT**开发生产级应用

### 对于企业用户
1. **直接使用 C++ Pro/TOOLKIT**
2. **参考官方文档和示例**
3. **遵循最佳实践**

## 下一步

1. **选择方案**: 根据需求选择合适的开发方案
2. **学习 API**: 阅读 Pro/TOOLKIT 文档
3. **实践练习**: 尝试修改示例代码
4. **项目应用**: 将 API 应用到实际项目中

## 参考资源

- PTC 官方文档: https://www.ptc.com/en/products/creo
- Pro/TOOLKIT API: https://support.ptc.com/help/creo/parametric/r7.0/usascii/index.html
- Creo 开发社区: https://community.ptc.com/

---

*最后更新：2026-03-13*
