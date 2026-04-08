# Creo 参数化建模面板

当前入口页：
[C:\Users\诸卓成\Documents\Playground\creo_output\creo_runner.html](C:\Users\诸卓成\Documents\Playground\creo_output\creo_runner.html)

## 这版走的是什么路线

这版不再把重点放在 UI 宏硬录制上，而是优先走 Creo 文档里可验证的接口：

- `pfcGetScript().pwlMdlFeaturesGet(...)`
- `pfcGetScript().pwlFeatureDimensionsGet(...)`
- `pfcGetScript().pwlDimensionValueSetByID(...)`
- `pfcGetScript().pwlMdlRegenerate(...)`

这样做的原因很直接：

- CreoJS 文档中的 `pfcSolid.CreateFeature(...)` 明确标注为 `Not implemented in the current release`
- 所以网页脚本不能稳定地“凭空创建拉伸特征”
- 但它可以稳定地读取现有原生特征的尺寸，并把新值写回去

## 推荐工作流

1. 在 Creo 里先打开一个模板零件
2. 模板零件里提前有一个原生特征
3. 对长方体，通常就是一个拉伸块
4. 对圆柱，通常就是一个圆拉伸或旋转体
5. 在页面里点“读取当前模型”
6. 页面会列出当前模型里的特征、特征 ID、尺寸名、尺寸值
7. 选中目标特征
8. 把 `宽/深/高` 或 `直径/高度` 绑定到对应尺寸名
9. 点“写入尺寸并再生”

## 配置文件

主配置：
[C:\Users\诸卓成\Documents\Playground\creo_mapkeys.json](C:\Users\诸卓成\Documents\Playground\creo_mapkeys.json)

其中新增了：

- `templateBindings.block`
- `templateBindings.cylinder`

你可以把常用模板特征的 `featureId`、`featureName`、尺寸名预先写进去，页面打开后会自动带出来。

## 仍然保留的宏能力

`new_part` 和旧的 `cfx` 还保留在配置里，作为补充能力。

但从“可维护”和“参数化稳定性”上看，优先建议用模板特征 + 尺寸回写，而不是继续扩展纯 UI 宏。

## 生成命令

```powershell
node .\creo_nl_bridge.js --prompt "创建一个100x50x20的长方体"
```

运行后会更新：

- [C:\Users\诸卓成\Documents\Playground\creo_output\intent.json](C:\Users\诸卓成\Documents\Playground\creo_output\intent.json)
- [C:\Users\诸卓成\Documents\Playground\creo_output\execution_plan.json](C:\Users\诸卓成\Documents\Playground\creo_output\execution_plan.json)
- [C:\Users\诸卓成\Documents\Playground\creo_output\creo_runner.html](C:\Users\诸卓成\Documents\Playground\creo_output\creo_runner.html)
