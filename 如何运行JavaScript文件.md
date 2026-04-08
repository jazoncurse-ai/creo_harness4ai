# 如何运行 JavaScript 文件

本文档说明如何在 Windows 系统上运行 Creo API 的 JavaScript 示例文件。

## 前提条件

### 1. 安装 Node.js
- 下载地址: https://nodejs.org/
- 推荐版本: LTS (长期支持版)
- 安装后重启电脑

### 2. 验证安装
打开命令提示符，输入：
```bash
node --version
```
应该显示类似 `v22.22.0` 的版本号。

## 运行方法

### 方法 1: 命令行运行（推荐）

#### 步骤 1: 打开命令提示符
- 按 `Win + R` 键
- 输入 `cmd`
- 按回车

#### 步骤 2: 切换到文件目录
```bash
cd C:\Users\诸卓成\Documents\Playground
```

#### 步骤 3: 运行 JavaScript 文件
```bash
node creo_api_example.js
```

### 方法 2: 使用批处理文件（最简单）

#### 双击运行
1. 找到 `run_creo_api.bat` 文件
2. 双击运行
3. 等待执行完成

#### 命令行运行
```bash
cd C:\Users\诸卓成\Documents\Playground
run_creo_api.bat
```

### 方法 3: 使用 Git Bash

#### 步骤 1: 打开 Git Bash
- 如果安装了 Git，右键点击文件夹选择 "Git Bash Here"

#### 步骤 2: 运行命令
```bash
cd /c/Users/诸卓成/Documents/Playground
node creo_api_example.js
```

### 方法 4: 使用 VS Code（推荐用于开发）

#### 步骤 1: 安装 VS Code
- 下载地址: https://code.visualstudio.com/

#### 步骤 2: 安装扩展
1. 打开 VS Code
2. 点击左侧扩展图标（或按 `Ctrl + Shift + X`）
3. 搜索并安装 "Code Runner"

#### 步骤 3: 打开项目
1. 文件 → 打开文件夹
2. 选择 `C:\Users\诸卓成\Documents\Playground`

#### 步骤 4: 运行代码
1. 右键点击 `creo_api_example.js`
2. 选择 "Run Code"
3. 查看输出窗口

## 文件说明

### 主要文件
- `creo_api_example.js` - JavaScript API 示例
- `run_creo_api.bat` - 批处理运行脚本

### 输出文件
- `creo_output/example_box.json` - 箱体模型数据
- `creo_output/example_cylinder.json` - 圆柱模型数据

## 常见问题

### 问题 1: "node 不是内部或外部命令"
**原因**: Node.js 未安装或未添加到 PATH
**解决**:
1. 重新安装 Node.js
2. 确保安装时勾选 "Add to PATH"
3. 重启电脑

### 问题 2: "找不到文件"
**原因**: 目录不正确
**解决**:
1. 确认当前目录: `cd C:\Users\诸卓成\Documents\Playground`
2. 查看文件列表: `dir`

### 问题 3: "权限被拒绝"
**原因**: 文件权限问题
**解决**:
1. 以管理员身份运行命令提示符
2. 或修改文件权限

## 运行结果示例

成功运行后，你应该看到类似以下输出：

```
Creo API 建模示例 (JavaScript/Node.js)
==================================================
Connecting to Creo...
Connected to Creo successfully

=== Creating parametric box: example_box ===
Dimensions: 100 x 50 x 20
Creating new part: example_box
New part created: example_box.prt
...
=== Box 'example_box' created successfully ===

=== Creating parametric cylinder: example_cylinder ===
...
=== Cylinder 'example_cylinder' created successfully ===

==================================================
All examples completed successfully!
==================================================
```

## 下一步

1. **查看输出文件**: 检查 `creo_output` 目录中的 JSON 文件
2. **修改示例**: 尝试修改参数创建不同的模型
3. **学习 API**: 阅读代码中的注释了解 API 用法
4. **创建自己的脚本**: 基于示例创建自己的自动化脚本

## 技术支持

如果遇到问题，可以：
1. 检查 Node.js 是否正确安装
2. 查看错误信息的具体内容
3. 确认文件路径是否正确
4. 重新运行批处理文件

---

*最后更新：2026-03-13*
