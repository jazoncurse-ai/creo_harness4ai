# Creo TOOLKIT 方程驱动曲线接口

日期：2026-04-11

## Canonical Action

`create_equation_curve`

## Queue Contract

```txt
action=create_equation_curve;name={feature_name};radius={R};length={L};pitch={p};param_min={a};param_max={b}[;csys={csys_name}]
```

当前稳定示例：

```txt
action=create_equation_curve;name=helix_spine;radius=0.700;length=4.500;pitch=0.300;param_min=0.0;param_max=1.0;
```

## Stable Defaults

- `csys = PRT_CSYS_DEF`
- `radius = 0.7`
- `length = 4.5`
- `pitch = 0.3`
- `param_min = 0.0`
- `param_max = 1.0`
- `feature_name = CODEX_EQ_CURVE` if omitted

## Official Basis

- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProDtmCrv.h`
- `D:\PTC\Creo10M050\Creo 10.0.5.0\Common Files\protoolkit\includes\ProElement.h`

## Feature Tree

方程曲线采用 `Curve from Equation` 官方元素树：

- `PRO_E_FEATURE_TYPE = PRO_FEAT_CURVE`
- `PRO_E_CURVE_TYPE = PRO_CURVE_TYPE_FROM_EQUATION`
- `PRO_E_STD_FEATURE_NAME`
- `PRO_E_CRV_FR_EQ_REF_CSYS`
- `PRO_E_CRV_FR_EQ_CSYS_TYPE`
- `PRO_E_CRV_FR_EQ_PARAM_MIN`
- `PRO_E_CRV_FR_EQ_PARAM_MAX`
- `PRO_E_CRV_ENTER_EQUATION`

## Equation Input Rule

方程文本必须：

1. 在写入前完成除 `t` 以外的变量替换
2. 作为一整块多行文本一次性输入
3. 通过 `ProStringToWstring(...)` 转宽字符
4. 只调用一次 `ProElementWstringSet(elem_eq, equation_w)`

当前稳定表达式：

```txt
x=0.7000*cos((2*pi*4.5000/0.3000)*t*360)
y=0.7000*sin((2*pi*4.5000/0.3000)*t*360)
z=4.5000*t
```

规则：

- `t` 是唯一保留变量
- `R/L/p` 必须在 API 写入前替换成数字
- `cos/sin` 角度项使用 `*360`

## Creation Rule

当前稳定主线是双路径：

1. 先手工构造公开元素树并尝试 `ProFeatureCreate(...)`
2. 若失败，则：
   - 生成与 GUI 手动成功树同结构的 XML
   - `ProElemtreeFromXMLCreate(...)`
   - 再 `ProFeatureCreate(...)`

当前项目中，稳定成功依赖 XML fallback。

## Failure Avoidance Rules

- 不要把 `R/L/p` 留给 Creo 解释
- 不要把 `x/y/z` 分多次写入 `PRO_E_CRV_ENTER_EQUATION`
- 不要把 C 格式占位符如 `%` 留在最终输入文本中
- 不要假定手工组树与 XML 反序列化树完全等价
- XML fallback 成功后，不要再释放原失败手工树 `root`

## Verified Outcome

当前接口已验证可以：

- 在当前 part 中创建方程驱动基准曲线
- 记录最近成功创建的 curve feature id
- 为后续普通 `sweep` trajectory 复用提供输入
