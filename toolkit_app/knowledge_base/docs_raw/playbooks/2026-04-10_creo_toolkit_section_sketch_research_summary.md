# Creo TOOLKIT Section / Sketch 研究与踩坑总结

日期：2026-04-10

适用范围：
- Creo TOOLKIT 中的 section 创建、sketch 写回、开放路径草绘、封闭轮廓草绘
- 当前项目里的 `codex_profiles.inc`、`codex_open_path_sketch.inc`、`codex_feature_ops.inc`

## 1. 核心对象关系

### 1.1 `standalone section` 和 `feature-owned sketch section` 不是同一个对象

这是本轮排查里最关键的结论。

- `ProSection2DAlloc()` 创建的是独立 section 模型
- feature 内部真正使用的是它自己 element tree 里的 `PRO_E_SKETCHER` 对应 section

所以：
- 可以单独创建 `.sec`
- 但**不能把独立 section 句柄直接当成 feature sketch 本体塞回去**

正确思路应该是：
1. 创建 incomplete feature
2. 从 `PRO_E_SKETCHER` 取出 feature 自己的 `cur_sec`
3. 在这个 `cur_sec` 上加实体、尺寸、参考
4. `Solve/Regenerate`
5. `ProElementSpecialvalueSet`
6. `Redefine`

### 1.2 section 能合法，不等于 sketch feature 一定能合法

官方 shape 枚举里明确存在：
- `PRO_SECSHAPE_1_OPEN_LOOP`
- `PRO_SECSHAPE_MULTI_OPEN_LOOPS`
- `PRO_SECSHAPE_1_CLOSED_LOOP`

这说明：
- API 层面**允许开放路径 section**
- 但某个具体 feature 上下文是否接受，还取决于它的 sketch 求解流程

## 2. 这轮确认下来的成功路径

### 2.1 第一个草绘：开放路径 sketch

当前验证通过的最稳定方法是：

1. 在 feature 自己的 sketch section 上加原生几何
2. 不走复杂约束组合
3. 先加一条关键驱动尺寸
4. 再 `Autodim`
5. 再 `Regenerate`
6. 再写回 sketch

最先跑通的是：
- 单条直线
- 给起点坐标尺寸
- 再 `Autodim`

后续确认过的经验：
- 纯“手工点尺寸 + 直接 Solve”不稳定
- “最少驱动尺寸 + Autodim + Regenerate”更容易被当前 sketch 上下文接受

### 2.2 第二个草绘：封闭轮廓 sketch

第二个草绘最终能稳定生成，依赖的是更接近旋转切除的“原生 sketch 语义”：

1. 不用抽象 `brep` 闭环直接赌 Creo 识别
2. 在挂载的 sketch section 里直接用原生 `Pro2dLinedef` 画三角形
3. 引入参考线/中心线作为定位基准
4. 补最少驱动尺寸
5. `Autodim + Regenerate + ShapeGet`

这说明：
- 对小尺寸闭合图形，**原生草绘语义比纯 brep 拓扑还原更稳**

## 3. 本轮踩坑和已确认的错误路径

### 3.1 误把外部 section 直接塞回 feature sketch

典型现象：
- GUI 中出现空草绘壳子
- 但里面没有实体

根因：
- sketch 真正认的是 `PRO_E_SKETCHER` 里的 section
- 不是你手里额外 `Alloc` 出来的 section

### 3.2 在错误上下文里强行套用 `PRO_CONSTRAINT_SAME_POINT`

官方约束 `PRO_CONSTRAINT_SAME_POINT` 适用于显式重合，但：
- 它更适合 Intent Manager 约束式流程
- 当前项目这条稳定链大多是 `IM = OFF + Solve/Regenerate`

所以在当前路径里：
- 不推荐用它当首选
- 更稳的是让连接点直接使用**同一组坐标值**

### 3.3 没有先转换到 section 坐标就加实体

对于 section API：
- `ProSectionEntityAdd()` 吃的是 section 2D 坐标
- 不是模型 3D 坐标，也不是屏幕坐标

风险表现：
- 两个看起来不同的点，在 section 里可能重合
- 最后被判成零长度线或退化段

### 3.4 `Autodim` 不是通杀方案

这轮已经明确：
- 对第一个开放路径，某些手工尺寸组合再叠 `Autodim` 会直接 `GENERAL_ERROR`
- 对第二个小三角闭环，纯 brep + `Autodim` 也不稳

结论：
- `Autodim` 需要建立在“当前 section 已经足够像 Creo 认可的 sketch”基础上
- 不能把它当成兜底魔法

### 3.5 小尺寸闭环对容差更敏感

第二个三角形整体边长约 `0.3 mm`。

确认过的现象：
- 这类小图形更容易受 `section epsilon` 影响
- `epsilon` 不是越大越宽松，过大反而更容易把小实体判成退化

本轮实践结论：
- 针对小轮廓，`1e-5 ~ 1e-6` 比 `0.1` 更合理

### 3.6 不要把普通 sweep 和 helical sweep 当同一个接口

本轮已经确认：
- 普通 `Sweep` 有公开 `ProSweep.h` 和对应 sample
- 真正 helical 的 `PRO_E_HLSWP_*` 虽然存在于 `ProElemId.h`
- 但公开样例和头文件支持不像普通 sweep 那样完整

因此：
- 不能把普通 sweep 树随便改参数就当 helical
- 真要做 helical，必须以真实 feature tree 或官方公开元素为准

## 4. 和官方 sample 对照后的稳定规则

### 4.1 先最小 create，再 extract，再 populate，再 redefine

这是官方 sample 反复出现的稳定节奏：

1. `Create incomplete feature`
2. `Extract element tree`
3. 取出 `PRO_E_SKETCHER`
4. populate section
5. `SpecialvalueSet`
6. `Redefine`

不要一开始就把所有树和所有几何一次性塞满。

### 4.2 路径草绘和主草绘要分开处理

本轮最终稳定的结论是：

- 第一个草绘：开放路径模块
- 第二个草绘：封闭轮廓模块

不能硬用同一套 section finalize。

### 4.3 “点位数据”和“草绘语义”要分开

用户给的坐标只应该作为：
- 几何输入
- 定位参考

真正建草绘时仍然要用原生 sketch 语义：
- `Pro2dLinedef`
- `Pro2dArcdef`
- projection reference
- centerline
- minimal dims

而不是只靠抽象顶点/边拓扑让 Creo 自己猜。

## 5. 当前项目里的建议架构

为了后面读取更快、token 更省，建议长期保持下面这层次：

- `codex_profiles.inc`
  - 数据结构
  - JSON / revolve-section / brep 读取
  - section population helper

- `codex_open_path_sketch.inc`
  - 开放路径专用逻辑
  - 最少尺寸策略
  - autodim / regenerate 策略

- `codex_feature_ops.inc`
  - 高层 feature 创建入口
  - 不写复杂 section 细节

- `codex_sweep_ops.inc`
  - sweep / helical / 3D spine 等特殊 feature-tree 组装

这样后面排查某一类问题时，只需要看对应模块，不需要再在大文件里来回翻。

## 6. 当前最值得坚持的项目规则

1. 不要把独立 section 直接当成 feature sketch 写回
2. 不要在未确认 sample 对应关系前自己发明 feature tree
3. 开放路径和封闭轮廓必须分模块处理
4. 先保证 geometry + minimal dims 成立，再决定是否 `Autodim`
5. 所有 sketch 问题都优先检查：
   - `Intent Manager`
   - `epsilon`
   - `ShapeGet`
   - construction / geometry entity
6. 对 feature tree 类问题，优先参考官方 sample 的创建顺序，而不是只看元素名

## 7. 后续建议

### 7.1 如果继续做 helical

优先顺序建议：

1. 如果官方 helical 树没有完整 sample，不要直接在主执行路径里即兴拼 tree
2. 优先用：
   - 已验证的 sketch seed
   - 已验证的普通 sweep / 3D spine sample 结构
3. 把真正 helical tree 实现隔离在单独模块中实验

### 7.2 如果继续做 section/sketch 稳定化

下一批最值得沉淀成 helper 的能力：

- `feature-owned sketch section` 的统一提取/写回 helper
- projection reference 的统一加入 helper
- `ShapeGet + construction check + epsilon log` 的统一诊断 helper

这样之后每次遇到空草绘，就不需要再重复临时打点。
