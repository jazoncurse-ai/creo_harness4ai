# CodexToolkitBridge 运行与开发基线（已验证）

本文档记录当前“已成功执行”的 Creo TOOLKIT 流程，后续开发必须以此为基线，不随意偏离。

## 1. 当前稳定目标

- 在 Creo 中激活一个空白 `PART`（可使用公司默认模板 `D:\PTC\CONFIG-MI-STD\start_files\mmgs_part_solid.prt`）。
- 通过 Codex 菜单执行 `pending_actions.txt` 队列。
- 能稳定完成“创建草绘特征”链路，不崩溃。

## 2. 已验证稳定流程（官方路径）

在 `src/codex_toolkit_bridge.c` 中，`CodexCreateRectangleSketchCurve(...)` 采用以下顺序：

1. 构造 `PRO_E_FEATURE_TREE`，设为 first feature extrude（不完整特征）。
2. `ProFeatureWithoptionsCreate(..., PRO_FEAT_CR_INCOMPLETE_FEAT, ...)`。
3. `ProFeatureElemtreeExtract(...)` 取已创建特征树。
4. 获取 `PRO_E_SKETCHER` 元素句柄。
5. 使用 `ProSection2DAlloc` 创建新的 2D section，并写入矩形几何（`CodexBuildRectangleSection`）。
6. `ProElementSpecialvalueSet(sketch_element, section)` 回写 section。
7. `ProFeatureWithoptionsRedefine(..., PRO_FEAT_CR_DEFINE_MISS_ELEMS, ...)` 完成特征定义。

这条链路是按本机官方示例思路收敛后的稳定版本。

## 3. 之前失败与当前成功的关键差异（反思）

- 之前：对特征树结构做了较多推断式拼装，容易触发 `-2(BAD_INPUTS)` 或导致 Creo 崩溃。
- 现在：严格贴合官方示例的调用顺序，减少“自我发挥”。

- 之前：在 `get_sketch_section` 后直接操作既有 section 句柄，生命周期和状态风险高。
- 现在：显式新建 section（`ProSection2DAlloc`）后再回写，行为更可控。

- 之前：错误信息结构体存在不安全整体拷贝风险。
- 现在：仅保留安全字段（`error_number`），避免悬空指针。

## 4. 运行与排障规范

- 每次执行都查看：
  - `D:\PTC\CodexToolkitBridge\queue\last_run_debug.txt`
  - Creo 崩溃时查看：`C:\Users\Public\Documents\traceback.log`
- 新改动必须先通过“不崩溃”验证，再做功能增强。
- 单次仅改一个高风险路径，保持可回退。

## 5. 后续开发守则（必须遵守）

- 先稳定，再扩展（草绘成功 > 拉伸成功 > 参数化增强）。
- 先官方样例同构，再业务封装。
- 不再做未经验证的元素树结构创新。
- 若再次出现崩溃，优先回到本基线并最小化改动重试。
