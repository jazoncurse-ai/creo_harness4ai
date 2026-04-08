# Creo 官方 API 学习与落地路径

更新时间: 2026-04-02

这份指南只基于两类资料整理:

- 你本机已经安装的 Creo 10.0.5.0 官方 Pro/TOOLKIT 头文件、库和样例
- PTC 官方在线文档

目标不是“知道一点 API 名字”，而是尽快进入下面这个闭环:

1. 用本地知识库查官方样例
2. 对照官方样例理解 API 调用顺序
3. 编译自己的 Toolkit DLL
4. 在 Creo 里加载 DLL
5. 用真实模型验证 API 行为

## 一、已经确认可用的本机条件

本机已验证:

- Creo 安装目录存在:
  - `D:\PTC\Creo10M050\Creo 10.0.5.0`
- 官方 Pro/TOOLKIT 头文件存在:
  - `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes`
- 官方 Pro/TOOLKIT 对象库存在:
  - `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\x86e_win64\obj`
- `protk_unlock.exe` 存在
- Visual Studio Build Tools 可被构建脚本自动找到
- 工作区已有可编译 Toolkit 工程:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app`
- 工作区已有本地官方知识库:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base`

已实际验证通过:

- `npm run creo:doctor`
- `npm run creo:preflight`
- `powershell -ExecutionPolicy Bypass -File .\toolkit_app\build_toolkit.ps1`

构建结果:

- 工作区 DLL:
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\x86e_win64\codex_toolkit_bridge.dll`
- 已发布 DLL:
  - `D:\PTC\CodexToolkitBridge\x86e_win64\codex_toolkit_bridge_20260402_131219.dll`
- 注册文件:
  - `D:\PTC\CodexToolkitBridge\protk.dat`

## 二、最重要的结论

### 1. 真正的官方建模主线是 Pro/TOOLKIT

如果目标是“顺畅用 API 操作 Creo”，主线应该是:

- C / C++ Pro/TOOLKIT

不是:

- Node 直接调用 Creo 建模 DLL
- 纯 JavaScript 假装直接控制内核建模

可以把 Node 层保留为:

- 自然语言解析
- 任务规划
- 队列写入
- 外围自动化

但真正创建零件、特征、草绘、圆角、孔、阵列时，核心执行层要落到 Pro/TOOLKIT DLL。

### 2. 你的机器已经具备“学习 + 编译 + 加载”的基本条件

这点很关键。现在不是从零搭环境，而是直接进入:

- 学官方样例
- 编译自己的 DLL
- 在 Creo 里注册加载
- 逐个验证 API

### 3. 学习时要以“官方样例调用顺序”为第一原则

很多 Creo API 问题不是 API 名字不知道，而是:

- 元素树结构不对
- selection 角色混用
- section 生命周期不对
- 把 first feature 路线误用到 second feature

所以学习顺序应始终是:

1. 先找官方样例
2. 再看头文件定义
3. 最后看你自己的桥接实现

## 三、你现在最该反复用的命令

在目录

- `C:\Users\诸卓成\Documents\Playground`

执行:

```powershell
npm run creo:doctor
npm run creo:preflight
npm run creo:kb:search -- ProFeatureWithoptionsCreate
npm run creo:kb:search -- ProMdlCurrentGet
npm run creo:kb:search -- user_initialize
powershell -ExecutionPolicy Bypass -File .\toolkit_app\build_toolkit.ps1
```

作用分别是:

- `creo:doctor`: 看安装、注册、构建、许可证可见性
- `creo:preflight`: 看 Toolkit 编译前条件和注册文件
- `creo:kb:search`: 在本地官方知识库里查 API 对应样例
- `build_toolkit.ps1`: 编译并发布 Toolkit DLL

## 四、最值得优先吃透的本地官方样例

以建模能力为主线，建议固定按这个顺序读:

1. `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_userguide\ptu_featcreat\UgSktFirstFeatureCreate.c`
2. `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_examples\pt_feature\TestExtrude.c`
3. `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\protk_appls\pt_examples\pt_feature\SketchFeatureCreate.c`

然后再扩展到:

- `UgSketchedCurveCreate`
- `UgSweepCreate`
- `UtilSect`
- `TestSelect`

各自重点:

- `UgSktFirstFeatureCreate.c`: 第一个草绘拉伸特征怎么起步
- `TestExtrude.c`: 拉伸特征、section、selection、redefine 的完整套路
- `SketchFeatureCreate.c`: 草绘特征与 section/feature tree 的关系

## 五、必须形成肌肉记忆的官方 API 生命周期

围绕特征创建，优先记住这条官方主线:

1. `ProMdlCurrentGet(...)`
2. `ProMdlToModelitem(...)`
3. `ProSelectionAlloc(...)`
4. 构造最小合法 element tree
5. `ProFeatureWithoptionsCreate(...)`
6. 必要时 `ProFeatureElemtreeExtract(...)`
7. 取 `PRO_E_SKETCHER` / `ProSection`
8. 补 section / autodim / regenerate
9. `ProFeatureWithoptionsRedefine(...)`

学习时要刻意区分三类对象:

- host model selection
- sketch/setup plane selection
- section handle

这三者不能混。

## 六、你工作区里已经有的“现成答案”

### 1. 官方桥接 DLL 源码

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c`

这里已经包含:

- `user_initialize`
- `user_terminate`
- 多处 `ProMdlCurrentGet`
- 多处 `ProFeatureWithoptionsCreate`

### 2. 官方执行经验总结

- `C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base\playbooks\2026-03-21_official_creo_toolkit_execution_runbook.md`

这份 runbook 的价值很高，因为它把官方样例里最容易踩坑的规则提前提炼出来了。

### 3. 本地离线搜索

你不需要每次手动翻几十个样例，优先用:

```powershell
npm run creo:kb:search -- ProFeatureWithoptionsCreate
npm run creo:kb:search -- ProSectionRegenerate
npm run creo:kb:search -- ProSelectionAlloc
npm run creo:kb:search -- ProFeatureElemtreeExtract
```

## 七、把 DLL 真正加载进 Creo 的最短路径

你现在已经有注册文件:

- `D:\PTC\CodexToolkitBridge\protk.dat`

Creo 里推荐这样做:

1. 打开 `Tools -> Auxiliary Applications -> Register`
2. 选择:
   - `D:\PTC\CodexToolkitBridge\protk.dat`
3. 确认应用被加载
4. 再测试菜单或命令是否出现

也可以走 `config.pro`:

- 参考
  - `C:\Users\诸卓成\Documents\Playground\toolkit_app\config.pro.snippet.txt`

## 八、建议你的学习节奏

### 第 1 阶段: 会查

目标:

- 看到 API 名字就能快速定位到官方样例

每天只做:

- `kb:search`
- 打开对应样例
- 写出这段 API 在样例中的角色

### 第 2 阶段: 会抄官方骨架

目标:

- 能照着官方样例写出 first feature / sketch / extrude 的最小闭环

只做三件事:

- 抄 element tree 结构
- 抄 selection 构造顺序
- 抄 create / extract / redefine 生命周期

### 第 3 阶段: 会改

目标:

- 在你自己的 `codex_toolkit_bridge.c` 里做小改动并重新编译验证

建议每次只改一类能力:

- 建新零件
- 建基准面
- 建草绘
- 拉伸
- 孔
- 圆角

### 第 4 阶段: 会封装

目标:

- 把底层 Toolkit API 包装成稳定动作

例如统一成:

- `create_part`
- `create_sketch`
- `create_extrude`
- `create_hole`
- `create_round`

这时 Node / CLI 层才适合往上接自然语言或流程编排。

## 九、当前仍需注意的点

### 1. 当前 shell 没暴露许可证环境变量

`creo:doctor` 提示:

- 当前 shell 中 `PTC_D_LICENSE_FILE` / `LM_LICENSE_FILE` 不可见

这不等于 Creo 不能运行，但如果后面要排查某些启动或 Toolkit 加载问题，许可证仍然要列入排查项。

### 2. 本机未发现 `online_help` 目录

PTC 官方文档说明通常存在本地 Help Center 路径，但你这台机器当前未找到:

- `Common Files\protoolkit\online_help`
- `Common Files\creojs\online_help`

所以当前更稳的资料入口是:

- `protk_appls` 官方源样例
- 工作区里的离线知识库
- PTC 在线官方文档

### 3. 编译通过不等于建模逻辑就完全正确

当前 DLL 已能编译发布，但要真正“顺畅操作 Creo”，还需要在 Creo 内逐条验证:

- 加载是否成功
- 菜单是否出现
- 第一个特征能否创建
- 重定义路径是否稳定
- section regenerate 是否稳定

## 十、接下来最值得做的一轮实操

建议下一轮就做这一个目标:

“在 Creo 中加载 `CodexToolkitBridge`，然后只验证一个官方动作: 当前零件中创建一个最简单的基准草绘拉伸特征。”

完成标准:

1. Creo 成功加载 `D:\PTC\CodexToolkitBridge\protk.dat`
2. 触发 `user_initialize`
3. 调用链能走到 `ProMdlCurrentGet(...)`
4. 对照官方样例完成一次 `ProFeatureWithoptionsCreate(...)`
5. 在模型树里看到真实特征

如果这一步稳定了，后面孔、圆角、阵列只是继续扩动作，不再是“能不能接通官方 API”的问题。
