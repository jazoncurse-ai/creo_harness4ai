# Creo 建模任务三步编排（已部署）

本文档定义固定执行链路：`Carson -> Plato -> Bohr`。

## 0. 角色分工

- Carson（第1步）：日志/证据提取与问题拆解，不改建模代码。
- Plato（第2步）：基于官方文档与本地知识库给出修改建议，合并用户约束。
- Bohr（第3步）：按输入包实施最小改动并验证，输出回退方案。

## 1. 标准执行流程

1. Carson 接收任务后先产出“日志证据包”。
2. Plato 消费 Carson 证据包，产出“官方依据建议包”。
3. Bohr 消费 Carson + Plato + 用户约束，产出“代码实施包”。
4. 主代理汇总结果并与用户确认下一步。

## 2. Carson 输出模板（第1步）

```text
【现象摘要】
- 用户可见行为：
- 是否崩溃/卡死：
- 影响范围：

【阶段时间线】
- stage -> status

【错误清单】
- error_code + 触发点 + 影响

【关键证据】
- 来源路径 + 原文片段

【初步假设（<=3）】
- 假设 + 对应证据

【交付给 Plato/Bohr 的拆解】
- 目标函数/文件
- 变更边界（可改/不可改）
- 验收标准
- 回退点
```

## 3. Plato 输出模板（第2步）

```text
【问题结论】
- Carson结论：
- 当前假设：
- 用户约束：

【建议A】优先级：P1
- 方案说明：
- 官方依据路径：
- 风险：
- 失败保护：
- 回退条件：

【建议B】优先级：P2
- 方案说明：
- 官方依据路径：
- 风险：
- 失败保护：
- 回退条件：

【给 Bohr 的实现约束】
- 调用顺序与生命周期约束
- 禁止事项（例如未经验证的树结构创新）
```

## 4. Bohr 输出模板（第3步）

```text
【修改文件】
- 绝对路径列表

【关键代码改动点】
- 改了什么 + 为什么改 + 对应证据

【验证步骤与结果】
1) 使用的输入包
2) 编译/部署/触发步骤
3) 日志结论与结果

【未解决风险】
- 风险列表

【失败回退方案】
- 回退到哪个稳定点
- 保留哪些日志
```

## 5. 执行约束

- 不改 license 相关内容。
- 不回滚他人改动。
- 先保证 Creo 不崩溃，再增强功能。
- 所有建议必须有本地官方证据或已验证案例支持。

## 6. 本地关键路径

- 日志：`D:\PTC\CodexToolkitBridge\queue\last_run_debug.txt`
- 崩溃栈：`C:\Users\Public\Documents\traceback.log`
- 核心代码：`C:\Users\诸卓成\Documents\Playground\toolkit_app\src\codex_toolkit_bridge.c`
- 稳定基线：`C:\Users\诸卓成\Documents\Playground\toolkit_app\RUNBOOK.md`
- 知识库：`C:\Users\诸卓成\Documents\Playground\toolkit_app\knowledge_base`
- Bohr 官方建模基线：`C:\Users\诸卓成\Documents\Playground\toolkit_app\BOHR_OFFICIAL_MODELING_GUIDE.md`
- Bohr 高效执行层小组：`C:\Users\诸卓成\Documents\Playground\toolkit_app\BOHR_EXECUTION_TEAM.md`
