# Creo TOOLKIT 方程曲线创建调试总结

日期：2026-04-11

## 目标

在 Creo TOOLKIT 中稳定创建 `Curve from Equation` 基准曲线特征，并为后续普通 `sweep` 轨迹复用提供可靠入口。

## 最终有效路径

当前验证通过的路径不是“直接手工建树后一次创建成功”，而是两段式：

1. 先按 `ProDtmCrv.h` 的公开元素树手工构造方程曲线特征树。
2. 如果 `ProFeatureCreate(...)` 直接创建失败，则：
   - 生成一份与 GUI 手动成功特征同结构的 XML 树
   - 通过 `ProElemtreeFromXMLCreate(...)` 读回 element tree
   - 再调用 `ProFeatureCreate(...)`

当前成功日志特征：

- `equation_curve_find_csys=0(NO_ERROR)`
- `equation_curve_build_tree=0(NO_ERROR)`
- `equation_curve_create_feature=-1(GENERAL_ERROR)`
- `equation_curve_write_xml_template=0(NO_ERROR)`
- `equation_curve_xml_read_tree=0(NO_ERROR)`
- `equation_curve_create_feature_from_xml=0(NO_ERROR)`
- `equation_curve_feature_created`

## 官方元素树

依据：

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProDtmCrv.h`
- 手动成功导出的 `D:\PTC\CodexToolkitBridge\queue\model_detail\feature_005_tree.xml`

方程曲线特征树：

- `PRO_E_FEATURE_TYPE = PRO_FEAT_CURVE`
- `PRO_E_CURVE_TYPE = PRO_CURVE_TYPE_FROM_EQUATION`
- `PRO_E_STD_FEATURE_NAME`
- `PRO_E_CRV_FR_EQ_REF_CSYS`
- `PRO_E_CRV_FR_EQ_CSYS_TYPE`
- `PRO_E_CRV_FR_EQ_PARAM_MIN`
- `PRO_E_CRV_FR_EQ_PARAM_MAX`
- `PRO_E_CRV_ENTER_EQUATION`

结论：

- 从公开头文件看，方程曲线没有额外公开 mandatory 元素。
- 但仅靠手工 `ProElementAlloc` 组出这 7 个元素，在当前项目上下文里仍可能被 Creo 整体拒绝。

## 方程文本规则

### 正确规则

方程必须整体作为一个 `wstring` 一次性输入到 `PRO_E_CRV_ENTER_EQUATION`。

推荐形式：

```c
ProStringToWstring(w_eq,
    "x=...\n"
    "y=...\n"
    "z=...");
ProElementWstringSet(elem_eq, w_eq);
```

### 已确认的要求

- 不要把 `x`、`y`、`z` 三行分三次写入元素。
- 不要把 C 格式占位符如 `%`、`%.4f` 留在最终传入文本里。
- 最终传入 Creo 的应当是纯公式文本。
- XML 中导出的成功方程文本本质上是多行 `wstring`，不是空格拼接的一行。

### 已排除的误判

以下不是根因：

- 公式复杂度
- 使用变量 `u` 还是 `t`
- 单行空格分隔还是多行换行分隔
- 公式是否简化到 `x=t / y=t / z=t`
- 甚至 `x=y` 这种极简式子

结论：

- 本轮问题不在公式数学本身，而在创建上下文/树创建路径。

## 原点坐标系选择

目标引用对象是当前模型原点坐标系：

- `feature.4`
- 名称：`PRT_CSYS_DEF`

实际调试结果：

- 按名字取 `PRT_CSYS_DEF`：
  - `equation_curve_find_csys=0(NO_ERROR)`
- 直接按 `feature.4` 取 CSYS：
  - `equation_curve_find_origin_feature4_csys=-23(OTHER)`

结论：

- 名字检索可用，当前主链可以继续使用。
- “按 feature 4 直接取 csys selection” 这条 helper 当前不可靠，后续应单独修，不要阻塞主任务。

## 根因分析

### 表面现象

手工建树阶段全部成功：

- 找到 CSYS
- 建立 element tree
- 写尝试树 XML 成功

但创建阶段失败：

- `equation_curve_create_feature=-1(GENERAL_ERROR); no feature detail`

### 更深一层结论

不是公式问题，也不是坐标系名字问题，而是：

- 纯手工组出来的 equation-curve tree，在当前 TOOLKIT 创建上下文里没有被 Creo 接受。
- 但将同结构内容改写成 XML，再通过 `ProElemtreeFromXMLCreate(...)` 读回后，Creo 可以接受。

这说明：

- 问题更像是手工 element tree 细节/内部状态与 XML 反序列化树不完全等价。
- 后续如果需要稳定性优先，应优先保留 XML fallback。

## 成功后卡死的原因

方程曲线创建成功后，程序一度仍然卡死。

日志定位：

- `equation_curve_create_feature_from_xml=0(NO_ERROR)`
- `equation_curve_feature_created`
- `equation_curve_cleanup_begin`
- `equation_curve_cleanup_xml_root_done`
- `equation_curve_cleanup_root_begin`
- 然后卡住，没有 `equation_curve_cleanup_root_done`

根因：

- 在 XML fallback 创建成功后，`ProElementFree(&root)` 会卡死。
- 这里的 `root` 是最初手工构造、但创建失败的那棵树。

修复方式：

- 当 XML fallback 创建成功后，将原手工树 `root` 置空，不再释放。

结论：

- 卡死不是 `save_model` 导致的。
- 卡死发生在方程曲线创建函数返回前的 cleanup 阶段。

## 关键踩坑记录

### 1. 误把问题归因到公式

错误做法：

- 反复修改三角函数、参数变量、换行/空格、角度制/弧度制。

事实：

- 即使把公式缩到极简 `x=y`，仍然卡在 `ProFeatureCreate(...)`。

结论：

- 当最小表达式也失败时，应立刻扩大排查范围，不要继续在公式层面试错。

### 2. 误以为只要 XML 看起来一致，手工建树就等价

事实：

- 手动成功特征导出的 XML 只有 7 个 mandatory 元素。
- 但手工 `ProElementAlloc` 构造同样 7 个元素，Creo 仍然整体拒绝。

结论：

- 对方程曲线这类特征，XML 反序列化树和手工组树不能假定完全等价。

### 3. 误判卡死在保存阶段

事实：

- 没有出现 `stage=model_save_begin`
- 说明还没进入 `save_model`

结论：

- 要优先用日志确认控制流位置，避免错判阶段。

### 4. cleanup 同样会成为卡点

事实：

- 创建已经成功，但 cleanup 里的 `ProElementFree(&root)` 仍能卡死。

结论：

- 对“主路径失败 + fallback 成功”的场景，cleanup 不能机械释放所有对象。
- 必须根据成功路径区分保留或跳过释放。

## 当前实现建议

方程曲线创建保留以下结构：

1. 先手工建树尝试创建
2. 失败后自动 XML fallback
3. XML fallback 成功后：
   - 记录 `g_codex_last_equation_curve_feature_id`
   - 不再释放原失败的 `root`

## 后续规则

- 方程曲线路径不要再先从公式文本猜问题。
- 优先检查：
  - selection 引用对象
  - element tree 创建方式
  - fallback 是否成功
  - cleanup 是否阻塞

- 如果目标是推进 sweep / thread 主链，优先复用“XML fallback 成功创建的 curve feature”，不要为了纯手工建树执着卡住主线。
