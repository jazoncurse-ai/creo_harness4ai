# Creo 官方接入路线

## 结论

这个仓库现在保留两条路线：

1. `creo_nl_bridge.js`
   这条路线可立即使用，做法是生成 `creo_output/creo_runner.html`，然后在 Creo 的 CreoJS 运行时里打开它，驱动一个已经存在的模板特征去改尺寸。

2. `creo_toolkit_preflight.js`
   这条路线用于走官方 Pro/TOOLKIT。它只做环境检查和 `protk.dat` 生成，不再假装 Node 可以直接调用 Creo 建模 API。

## 为什么不再用 Node 直接调 DLL

- `otk_browser_creojs.dll` 能被加载，不代表它导出了 `ProMdlNew` 这类 Pro/TOOLKIT 建模函数。
- 本机实测结果是：DLL 可加载，但 `ProMdlNew` 找不到导出。
- 所以 `Node + koffi + otk_browser_creojs.dll` 不能当作官方建模 API 接口。

## 现在怎么用

### 立即可用

```powershell
npm run creo:nl -- --prompt "创建一个100x50x20的长方体"
```

然后在 Creo 中打开：

`C:\Users\诸卓成\Documents\Playground\creo_output\creo_runner.html`

### 官方 Pro/TOOLKIT 准备

```powershell
npm run creo:preflight
```

它会：

- 检查本机 Creo/CreoJS/Pro/TOOLKIT 目录是否存在
- 检查 `cl.exe` 和 `protk_unlock.exe`
- 生成一个待填写的 `toolkit_app\protk.dat`
- 生成一个可加入 `config.pro` 的 `toolkit_app\config.pro.snippet.txt`
- 通过 `npm run creo:doctor` 还能检查安装介质是否还在

后面你需要补上真正编译出来的 DLL，并确保它导出 `user_initialize` 和 `user_terminate`，再让 Creo 通过 `protk.dat` 或 `config.pro` 加载。

## 诊断接口

```powershell
npm run creo:bridge
```

启动后访问：

- `http://localhost:3000/api/health`
- `http://localhost:3000/api/diagnostics`

这两个接口现在只报告真实状态，不再返回“模拟成功”。
