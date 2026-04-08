const express = require("express");
const path = require("path");
const {
  loadFreshWorkspaceModule,
  getOrchestratorInfo,
} = require("./creo_hot_reload_worker");
const {
  buildKnowledgePack,
  getPipelineCatalog,
} = require("./creo_hubble_context");

const PORT = Number(process.env.CREO_COPILOT_PORT || 3001);
const ORCHESTRATOR_MODULE = "creo_nl_orchestrator.js";

function getFreshOrchestrator() {
  return loadFreshWorkspaceModule(ORCHESTRATOR_MODULE);
}

function renderNlUiPage() {
  return `<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Creo Copilot NL Console</title>
  <style>
    :root {
      color-scheme: dark;
      --bg: #0b1020;
      --panel: #111a33;
      --panel-2: #16203d;
      --accent: #63d2ff;
      --accent-2: #7cffa7;
      --text: #eef4ff;
      --muted: #9db0d4;
      --border: rgba(255,255,255,0.12);
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: "Segoe UI", Arial, sans-serif;
      background: radial-gradient(circle at top left, #18264a, var(--bg));
      color: var(--text);
    }
    .wrap {
      max-width: 1100px;
      margin: 0 auto;
      padding: 32px 20px 48px;
    }
    .hero {
      display: flex;
      justify-content: space-between;
      gap: 20px;
      align-items: flex-start;
      margin-bottom: 20px;
    }
    .card {
      background: rgba(17,26,51,0.92);
      border: 1px solid var(--border);
      border-radius: 18px;
      box-shadow: 0 24px 80px rgba(0,0,0,.32);
      backdrop-filter: blur(16px);
    }
    .panel {
      padding: 18px;
    }
    h1, h2 { margin: 0 0 10px; }
    p { margin: 0 0 12px; color: var(--muted); line-height: 1.5; }
    textarea {
      width: 100%;
      min-height: 140px;
      resize: vertical;
      border-radius: 14px;
      border: 1px solid var(--border);
      background: var(--panel-2);
      color: var(--text);
      padding: 14px;
      font-size: 14px;
      line-height: 1.5;
      outline: none;
    }
    .row { display: flex; gap: 10px; flex-wrap: wrap; margin-top: 12px; }
    button {
      border: 0;
      border-radius: 999px;
      padding: 10px 16px;
      font-weight: 600;
      cursor: pointer;
      color: #08111f;
      background: linear-gradient(135deg, var(--accent), var(--accent-2));
    }
    button.secondary {
      background: #2a3557;
      color: var(--text);
      border: 1px solid var(--border);
    }
    pre {
      white-space: pre-wrap;
      word-break: break-word;
      background: #08111f;
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px;
      min-height: 220px;
      overflow: auto;
    }
    .grid {
      display: grid;
      grid-template-columns: 1.2fr 0.8fr;
      gap: 18px;
    }
    .muted { color: var(--muted); }
    @media (max-width: 920px) {
      .hero, .grid { grid-template-columns: 1fr; display: grid; }
      .hero { display: grid; }
    }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="hero">
      <div class="card panel" style="flex:1">
        <h1>Creo Copilot NL Console</h1>
        <p>Hot-reload planning entry for Hubble, Bernoulli, and Bohr (Darwin). This page stays stable while the planner code reloads from disk.</p>
      </div>
      <div class="card panel" style="min-width:280px">
        <h2>Pipeline</h2>
        <p class="muted" id="pipeline-status">Loading...</p>
      </div>
    </div>

    <div class="grid">
      <div class="card panel">
        <h2>Prompt</h2>
        <textarea id="prompt" placeholder="Describe the model you want...">create block 100x60x20</textarea>
        <div class="row">
          <button onclick="runAction('context')">Context</button>
          <button onclick="runAction('parse')" class="secondary">Parse</button>
          <button onclick="runAction('plan')" class="secondary">Plan</button>
          <button onclick="runAction('execute')">Execute</button>
          <button onclick="reloadPlanner()" class="secondary">Reload</button>
        </div>
      </div>
      <div class="card panel">
        <h2>Knowledge Pack / Output</h2>
        <pre id="output">Ready.</pre>
      </div>
    </div>
  </div>
  <script>
    const output = document.getElementById('output');
    const promptBox = document.getElementById('prompt');
    const pipeline = document.getElementById('pipeline-status');

    async function requestJson(url, options = {}) {
      const response = await fetch(url, {
        headers: { 'Content-Type': 'application/json' },
        ...options
      });
      const text = await response.text();
      try {
        return { ok: response.ok, data: JSON.parse(text) };
      } catch {
        return { ok: response.ok, data: text };
      }
    }

    async function refreshPipeline() {
      const result = await requestJson('/api/pipeline/status');
      pipeline.textContent = JSON.stringify(result.data, null, 2);
    }

    async function runAction(kind) {
      const prompt = promptBox.value.trim();
      if (!prompt) {
        output.textContent = 'Prompt is required.';
        return;
      }
      const route = kind === 'context' ? '/api/nl/context?prompt=' + encodeURIComponent(prompt)
        : '/api/nl/' + kind;
      const options = kind === 'context' ? {} : {
        method: 'POST',
        body: JSON.stringify({ prompt })
      };
      const result = await requestJson(route, options);
      output.textContent = JSON.stringify(result.data, null, 2);
      await refreshPipeline();
    }

    async function reloadPlanner() {
      const result = await requestJson('/api/nl/reload', { method: 'POST', body: '{}' });
      output.textContent = JSON.stringify(result.data, null, 2);
      await refreshPipeline();
    }

    refreshPipeline();
  </script>
</body>
</html>`;
}

function createApp() {
  const app = express();
  app.use(express.json());

  app.get("/api/health", (req, res) => {
    res.json({
      status: "ok",
      service: "creo-copilot",
      hotReload: {
        enabled: true,
        host: "node",
        orchestrator: getOrchestratorInfo(),
      },
      supportedIntent: ["create_block", "create_cylinder", "create_bracket", "create_through_hole"],
      uiEntry: "/ui/nl",
      pipelineEndpoint: "/api/pipeline/status",
      pipeline: getPipelineCatalog(),
    });
  });

  app.get("/api/pipeline/status", (req, res) => {
    res.json({
      success: true,
      hotReload: true,
      orchestrator: getOrchestratorInfo(),
      pipeline: getPipelineCatalog(),
    });
  });

  app.get("/api/pipeline/capabilities", (req, res) => {
    res.json({
      success: true,
      pipeline: getPipelineCatalog(),
    });
  });

  app.get("/api/nl/status", (req, res) => {
    res.json({
      success: true,
      hotReload: true,
      orchestrator: getOrchestratorInfo(),
      pipeline: getPipelineCatalog(),
    });
  });

  app.get("/api/nl/context", (req, res) => {
    const prompt = String(req.query?.prompt || "");
    if (!prompt.trim()) {
      res.status(400).json({ success: false, error: "prompt is required" });
      return;
    }

    const { parseIntent, buildExecutionPlan } = getFreshOrchestrator();
    const intent = parseIntent(prompt);
    const plan = buildExecutionPlan(intent);
    res.json({
      success: true,
      intent,
      plan,
      knowledgePack: buildKnowledgePack(prompt, intent, plan),
    });
  });

  app.post("/api/nl/parse", (req, res) => {
    const prompt = String(req.body?.prompt || "");
    if (!prompt.trim()) {
      res.status(400).json({ success: false, error: "prompt is required" });
      return;
    }

    const { parseIntent } = getFreshOrchestrator();
    res.json({
      success: true,
      intent: parseIntent(prompt),
    });
  });

  app.post("/api/nl/plan", (req, res) => {
    const prompt = String(req.body?.prompt || "");
    if (!prompt.trim()) {
      res.status(400).json({ success: false, error: "prompt is required" });
      return;
    }

    const { parseIntent, buildExecutionPlan } = getFreshOrchestrator();
    const intent = parseIntent(prompt);
    const plan = buildExecutionPlan(intent);
    res.json({
      success: true,
      intent,
      plan,
      knowledgePack: buildKnowledgePack(prompt, intent, plan),
    });
  });

  app.post("/api/nl/execute", (req, res) => {
    const prompt = String(req.body?.prompt || "");
    if (!prompt.trim()) {
      res.status(400).json({ success: false, error: "prompt is required" });
      return;
    }

    const { createExecutionJob } = getFreshOrchestrator();
    const job = createExecutionJob(prompt);
    res.json({
      success: true,
      job,
      knowledgePack: job.knowledgePack,
      nextStep:
        "The next step is to map plan.steps to Toolkit menu commands or DLL exports. Creo does not need a restart when only the planner changes.",
    });
  });

  app.post("/api/nl/reload", (req, res) => {
    res.json({
      success: true,
      hotReload: true,
      orchestrator: getOrchestratorInfo(),
      pipeline: getPipelineCatalog(),
    });
  });

  app.get("/ui/nl", (req, res) => {
    res.setHeader("Content-Type", "text/html; charset=utf-8");
    res.send(renderNlUiPage());
  });

  app.get("/", (req, res) => {
    res.redirect("/ui/nl");
  });

  app.use("/jobs", express.static(path.join(process.cwd(), "creo_output", "jobs")));
  return app;
}

function main() {
  const app = createApp();
  app.listen(PORT, () => {
    console.log(`Creo Copilot Server listening on http://localhost:${PORT}`);
    console.log("POST /api/nl/parse with {\"prompt\":\"Create a 100x60x20 block\"}");
  });
}

if (require.main === module) {
  main();
}

module.exports = {
  createApp,
};
