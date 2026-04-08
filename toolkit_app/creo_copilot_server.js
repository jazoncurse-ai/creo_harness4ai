"use strict";

const http = require("http");
const fs = require("fs");
const path = require("path");
const url = require("url");
const orchestrator = require("./creo_nl_orchestrator");

const PORT = 3001;
const ROOT = __dirname;
const WORKSPACE_ROOT = path.resolve(ROOT, "..");
const OUTPUT_DIR = path.join(WORKSPACE_ROOT, "creo_output");

let bridgeModule = null;
try {
  bridgeModule = require(path.join(WORKSPACE_ROOT, "creo_bridge_server.js"));
} catch (_error) {
  bridgeModule = null;
}

function sendJson(res, status, payload) {
  res.writeHead(status, { "Content-Type": "application/json; charset=utf-8" });
  res.end(JSON.stringify(payload, null, 2));
}

function sendHtml(res, html) {
  res.writeHead(200, { "Content-Type": "text/html; charset=utf-8" });
  res.end(html);
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    let data = "";
    req.on("data", (chunk) => {
      data += chunk;
    });
    req.on("end", () => resolve(data));
    req.on("error", reject);
  });
}

function getOrchestratorStamp() {
  const p = path.join(ROOT, "creo_nl_orchestrator.js");
  const s = fs.statSync(p);
  return s.mtime.toISOString();
}

function ensureOutputDir() {
  if (!fs.existsSync(OUTPUT_DIR)) {
    fs.mkdirSync(OUTPUT_DIR, { recursive: true });
  }
}

function csvEscape(value) {
  return `"${String(value == null ? "" : value).replace(/"/g, '""')}"`;
}

function extractCurrentComponents() {
  if (!bridgeModule || typeof bridgeModule.buildDiagnostics !== "function") {
    return [];
  }
  const diagnostics = bridgeModule.buildDiagnostics();
  return (diagnostics.candidates || []).map((item) => ({
    partName: String(item.label || ""),
    sourcePath: String(item.path || ""),
  }));
}

function getWindchillConfig() {
  return {
    enabled: Boolean(process.env.WINDCHILL_BASE_URL),
    baseUrl: String(process.env.WINDCHILL_BASE_URL || "").replace(/\/+$/, ""),
    partsPath: String(process.env.WINDCHILL_PARTS_PATH || "/Windchill/servlet/odata/v5/ProdMgmt/Parts"),
    partNameField: String(process.env.WINDCHILL_PART_NAME_FIELD || "Name"),
    modifierField: String(process.env.WINDCHILL_MODIFIER_FIELD || "LastModifiedBy"),
    token: String(process.env.WINDCHILL_TOKEN || ""),
    username: String(process.env.WINDCHILL_USERNAME || ""),
    password: String(process.env.WINDCHILL_PASSWORD || ""),
  };
}

function buildAuthHeaders(config) {
  if (config.token) {
    return { Authorization: `Bearer ${config.token}` };
  }
  if (config.username || config.password) {
    const basic = Buffer.from(`${config.username}:${config.password}`, "utf8").toString("base64");
    return { Authorization: `Basic ${basic}` };
  }
  return {};
}

function extractModifierValue(raw) {
  if (raw == null) return "";
  if (typeof raw === "string") return raw;
  if (typeof raw === "number" || typeof raw === "boolean") return String(raw);
  if (typeof raw === "object") {
    if (raw.Name) return String(raw.Name);
    if (raw.name) return String(raw.name);
    if (raw.Display) return String(raw.Display);
    if (raw.display) return String(raw.display);
    if (raw.UserName) return String(raw.UserName);
    if (raw.userName) return String(raw.userName);
    if (raw.id) return String(raw.id);
  }
  return "";
}

async function fetchModifierFromWindchill(partName, config) {
  if (!config.enabled) {
    return { modifier: "", note: "WINDCHILL_BASE_URL is not configured" };
  }

  const safeName = String(partName || "").replace(/'/g, "''");
  const filter = `$filter=${encodeURIComponent(`${config.partNameField} eq '${safeName}'`)}`;
  const top = "$top=1";
  const requestUrl = `${config.baseUrl}${config.partsPath}?${filter}&${top}`;

  try {
    const response = await fetch(requestUrl, {
      method: "GET",
      headers: {
        Accept: "application/json",
        ...buildAuthHeaders(config),
      },
    });

    if (!response.ok) {
      return { modifier: "", note: `HTTP ${response.status}` };
    }

    const data = await response.json();
    const list = Array.isArray(data?.value)
      ? data.value
      : Array.isArray(data?.items)
      ? data.items
      : Array.isArray(data)
      ? data
      : [];

    const first = list[0] || {};
    const modifierRaw =
      first[config.modifierField] ||
      first.LastModifiedBy ||
      first.ModifiedBy ||
      first.modifier ||
      first.modifiedBy ||
      first.lastModifiedBy ||
      "";

    return { modifier: extractModifierValue(modifierRaw), note: "" };
  } catch (error) {
    return { modifier: "", note: `request failed: ${error.message}` };
  }
}

async function buildComponentModifierTable(componentsInput) {
  const fallback = extractCurrentComponents();
  const normalized = Array.isArray(componentsInput)
    ? componentsInput.map((item) => {
        if (typeof item === "string") {
          return { partName: item, sourcePath: "" };
        }
        return {
          partName: String(item?.partName || item?.name || item?.label || ""),
          sourcePath: String(item?.sourcePath || item?.path || ""),
        };
      })
    : [];

  const components = normalized.filter((x) => x.partName).length > 0 ? normalized : fallback;
  const config = getWindchillConfig();

  const rows = [];
  for (let i = 0; i < components.length; i += 1) {
    const comp = components[i];
    const lookup = await fetchModifierFromWindchill(comp.partName, config);
    rows.push({
      index: i + 1,
      partName: comp.partName,
      modifier: lookup.modifier,
      sourcePath: comp.sourcePath || "",
      note: lookup.note || "",
    });
  }

  ensureOutputDir();
  const csvPath = path.join(OUTPUT_DIR, "component_part_modifier_table.csv");
  const mdPath = path.join(OUTPUT_DIR, "component_part_modifier_table.md");

  const csvLines = [
    ["序号", "组件零件名称", "修改者", "来源路径", "备注"].map(csvEscape).join(","),
    ...rows.map((r) => [r.index, r.partName, r.modifier, r.sourcePath, r.note].map(csvEscape).join(",")),
  ];
  fs.writeFileSync(csvPath, csvLines.join("\n"), "utf8");

  const mdLines = [
    "| 序号 | 组件零件名称 | 修改者 | 来源路径 | 备注 |",
    "|---:|---|---|---|---|",
    ...rows.map(
      (r) =>
        `| ${r.index} | ${r.partName || "(空)"} | ${r.modifier || "(空)"} | ${r.sourcePath || "(空)"} | ${r.note || ""} |`
    ),
  ];
  fs.writeFileSync(mdPath, mdLines.join("\n"), "utf8");

  return {
    ok: true,
    count: rows.length,
    windchillConfigured: config.enabled,
    output: { csvPath, mdPath },
    rows,
  };
}

function uiHtml() {
  return `<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <title>Creo NL Console</title>
  <style>
    body{font-family:Segoe UI,Arial,sans-serif;background:#f3f5f7;margin:0;padding:24px;color:#1c2733}
    .wrap{max-width:980px;margin:0 auto}
    .panel{background:#fff;border:1px solid #d8e0e8;border-radius:14px;padding:20px;box-shadow:0 8px 24px rgba(0,0,0,.06)}
    textarea{width:100%;min-height:140px;padding:14px;border:1px solid #cbd5df;border-radius:10px;font-size:15px;resize:vertical}
    .row{display:flex;gap:12px;margin-top:14px;flex-wrap:wrap}
    button{background:#0f6cbd;color:#fff;border:none;border-radius:10px;padding:10px 16px;font-size:14px;cursor:pointer}
    button.alt{background:#3b4a59}
    pre{background:#0b1220;color:#d7e3f4;border-radius:12px;padding:16px;overflow:auto;min-height:180px}
    .muted{color:#617282;font-size:13px}
  </style>
</head>
<body>
  <div class="wrap">
    <div class="panel">
      <h2>Creo Front-end Prompt</h2>
      <div class="muted">输入一句话，直接生成或修改当前模型。规划逻辑热更新，无需重启 Creo。</div>
      <textarea id="prompt">给当前模型倒圆角 1mm</textarea>
      <div class="row">
        <button onclick="run('parse')">解析</button>
        <button onclick="run('plan')" class="alt">规划</button>
        <button onclick="run('execute')">执行并写入队列</button>
        <button onclick="reloadPlanner()" class="alt">刷新规划器</button>
        <button onclick="exportModifiers()" class="alt">提取组件修改者表</button>
      </div>
    </div>
    <div class="panel" style="margin-top:16px">
      <pre id="out">ready</pre>
    </div>
  </div>
  <script>
    async function run(kind){
      const prompt=document.getElementById('prompt').value;
      const res=await fetch('/api/nl/'+kind,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({prompt})});
      const data=await res.json();
      document.getElementById('out').textContent=JSON.stringify(data,null,2);
    }
    async function reloadPlanner(){
      const res=await fetch('/api/nl/reload',{method:'POST'});
      const data=await res.json();
      document.getElementById('out').textContent=JSON.stringify(data,null,2);
    }
    async function exportModifiers(){
      const res=await fetch('/api/plm/component-modifiers',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});
      const data=await res.json();
      document.getElementById('out').textContent=JSON.stringify(data,null,2);
    }
  </script>
</body>
</html>`;
}

const server = http.createServer(async (req, res) => {
  const parsed = url.parse(req.url, true);

  if (req.method === "GET" && parsed.pathname === "/ui/nl") {
    return sendHtml(res, uiHtml());
  }

  if (req.method === "GET" && parsed.pathname === "/api/pipeline/status") {
    return sendJson(res, 200, {
      ok: true,
      port: PORT,
      orchestratorTimestamp: getOrchestratorStamp(),
      capabilityMap: orchestrator.readCapabilityMap(),
    });
  }

  if (req.method === "GET" && parsed.pathname === "/api/pipeline/capabilities") {
    return sendJson(res, 200, orchestrator.readCapabilityMap());
  }

  if (req.method === "GET" && parsed.pathname === "/api/nl/context") {
    const prompt = String(parsed.query.prompt || "");
    const intent = orchestrator.parsePrompt(prompt);
    return sendJson(res, 200, orchestrator.buildKnowledgePack(prompt, intent));
  }

  if (req.method === "POST" && ["/api/nl/parse", "/api/nl/plan", "/api/nl/execute"].includes(parsed.pathname)) {
    const raw = await readBody(req);
    const body = raw ? JSON.parse(raw) : {};
    const prompt = String(body.prompt || "");

    if (parsed.pathname === "/api/nl/parse") {
      return sendJson(res, 200, { ok: true, intent: orchestrator.parsePrompt(prompt) });
    }
    if (parsed.pathname === "/api/nl/plan") {
      return sendJson(res, 200, { ok: true, job: orchestrator.planPrompt(prompt) });
    }
    return sendJson(res, 200, { ok: true, job: orchestrator.createExecutionJob(prompt) });
  }

  if (req.method === "POST" && parsed.pathname === "/api/nl/reload") {
    delete require.cache[require.resolve("./creo_nl_orchestrator")];
    return sendJson(res, 200, {
      ok: true,
      orchestratorTimestamp: getOrchestratorStamp(),
    });
  }

  if (req.method === "POST" && parsed.pathname === "/api/plm/component-modifiers") {
    const raw = await readBody(req);
    const body = raw ? JSON.parse(raw) : {};
    const result = await buildComponentModifierTable(body.components);
    return sendJson(res, 200, result);
  }

  res.writeHead(404);
  res.end("not found");
});

server.listen(PORT, "127.0.0.1", () => {
  process.stdout.write(`Creo Copilot server listening on http://127.0.0.1:${PORT}\n`);
});
