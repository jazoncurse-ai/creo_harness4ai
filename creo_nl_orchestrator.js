const fs = require("fs");
const path = require("path");
const crypto = require("crypto");
const { buildKnowledgePack, getPipelineCatalog } = require("./creo_hubble_context");

const OUTPUT_ROOT = path.join(process.cwd(), "creo_output", "jobs");
const TOOLKIT_QUEUE_ROOT = "D:\\PTC\\CodexToolkitBridge\\queue";

function slugifyName(value, fallback = "nl_part") {
  const source = String(value || "")
    .trim()
    .toLowerCase()
    .replace(/[^a-z0-9_\-\u4e00-\u9fa5]+/g, "_")
    .replace(/^_+|_+$/g, "");
  return source || fallback;
}

function normalizePrompt(prompt) {
  return String(prompt || "")
    .replace(/[，、；;]/g, " ")
    .replace(/[（）]/g, " ")
    .replace(/[×＊*]/g, "x")
    .replace(/\s+/g, " ")
    .trim();
}

function parsePartName(prompt) {
  const patterns = [
    /(?:名称|名字叫|名字|命名为|叫做|叫)\s*([a-zA-Z0-9_\-\u4e00-\u9fa5]+)/,
    /named\s+([a-zA-Z0-9_\-]+)/i,
  ];

  for (const pattern of patterns) {
    const match = prompt.match(pattern);
    if (match) {
      return slugifyName(match[1], "nl_part");
    }
  }

  return "nl_part";
}

function parseUnits(prompt) {
  if (/inch|inches|英寸/i.test(prompt)) {
    return "in";
  }
  if (/cm|厘米/i.test(prompt)) {
    return "cm";
  }
  return "mm";
}

function parseBlock(prompt) {
  const compactPattern = /(\d+(?:\.\d+)?)\s*x\s*(\d+(?:\.\d+)?)\s*x\s*(\d+(?:\.\d+)?)/i;
  const labeledPattern =
    /长\s*(\d+(?:\.\d+)?)\s*(?:宽|x)\s*(\d+(?:\.\d+)?)\s*(?:高|厚)\s*(\d+(?:\.\d+)?)/i;
  const match = prompt.match(compactPattern) || prompt.match(labeledPattern);
  if (!match) {
    return null;
  }

  return {
    kind: "block",
    length: Number(match[1]),
    width: Number(match[2]),
    height: Number(match[3]),
  };
}

function parseHole(prompt) {
  const diameterMatch = prompt.match(/(?:直径|孔径)\s*(\d+(?:\.\d+)?)/i);
  if (!diameterMatch || !/孔|hole/i.test(prompt)) {
    return null;
  }

  const through = /通孔|贯穿|through/i.test(prompt);
  return {
    kind: through ? "through_hole" : "blind_hole",
    diameter: Number(diameterMatch[1]),
    placement: /中间|中心|居中/i.test(prompt) ? "center" : "unspecified",
  };
}

function parseIntent(prompt) {
  const normalized = normalizePrompt(prompt);
  const partName = parsePartName(normalized);
  const units = parseUnits(normalized);
  const baseFeature = parseBlock(normalized);
  const holeFeature = parseHole(normalized);
  const issues = [];

  if (!baseFeature) {
    issues.push("当前最小编排器只识别长方体尺寸，例如 100x60x20。");
  }

  if (/圆柱|cylinder|球|sphere|扫掠|loft|倒角|圆角|阵列/i.test(normalized)) {
    issues.push("检测到超出当前最小能力集的特征，现阶段仅保证长方体和简单孔。");
  }

  return {
    sourcePrompt: prompt,
    normalizedPrompt: normalized,
    partName,
    units,
    modelIntent: {
      modelType: baseFeature ? "part" : "unknown",
      baseFeature,
      features: holeFeature ? [holeFeature] : [],
    },
    status: issues.length === 0 ? "ready" : "needs_review",
    issues,
  };
}

function buildExecutionPlan(intent) {
  const steps = [];
  const base = intent.modelIntent.baseFeature;
  const featureList = intent.modelIntent.features || [];

  steps.push({
    id: "create_part",
    action: "create_part",
    params: {
      name: intent.partName,
      units: intent.units,
    },
  });

  if (base) {
    steps.push({
      id: "create_block",
      action: "create_block",
      params: {
        length: base.length,
        width: base.width,
        height: base.height,
      },
    });
  }

  for (const feature of featureList) {
    if (feature.kind === "through_hole") {
      steps.push({
        id: "create_center_hole",
        action: "create_through_hole",
        params: {
          diameter: feature.diameter,
          placement: feature.placement,
        },
      });
    }
  }

  steps.push({
    id: "save_model",
    action: "save_model",
    params: {
      suggestedName: intent.partName,
    },
  });

  return {
    version: 1,
    intentSummary: {
      partName: intent.partName,
      units: intent.units,
      status: intent.status,
    },
    supportedByCurrentToolkit: intent.status === "ready",
    steps,
  };
}

function formatActionLine(step) {
  const pairs = Object.entries(step.params || {}).map(([key, value]) => `${key}=${value}`);
  return [`action=${step.action}`, `id=${step.id}`, ...pairs].join(";");
}

function writeToolkitQueue(job) {
  fs.mkdirSync(TOOLKIT_QUEUE_ROOT, { recursive: true });

  const base = job.intent.modelIntent.baseFeature || {};
  const hole = (job.intent.modelIntent.features || []).find((item) => item.kind === "through_hole");

  const pendingJobLines = [
    `job_id=${job.id}`,
    `status=${job.status}`,
    `part_name=${job.intent.partName}`,
    `units=${job.intent.units}`,
    `shape=${base.kind || "unknown"}`,
    `length=${base.length ?? ""}`,
    `width=${base.width ?? ""}`,
    `height=${base.height ?? ""}`,
    `hole_kind=${hole ? hole.kind : ""}`,
    `hole_diameter=${hole ? hole.diameter : ""}`,
    `hole_placement=${hole ? hole.placement : ""}`,
    `prompt=${job.intent.normalizedPrompt}`,
  ];

  const actionLines = job.plan.steps.map(formatActionLine);
  const summaryLines = [
    `Job ${job.id}`,
    `Part: ${job.intent.partName}`,
    `Units: ${job.intent.units}`,
    `Status: ${job.status}`,
    `Mainline: ${job.knowledgePack?.mainline?.activeBracketRibRoute || "n/a"}`,
    `Route status: ${job.knowledgePack?.routingHint || "n/a"}`,
    `Capability family: ${job.knowledgePack?.capabilityFamily || "unknown"}`,
    "",
    "Planned steps:",
    ...job.plan.steps.map((step, index) => `${index + 1}. ${step.action}`),
  ];

  fs.writeFileSync(path.join(TOOLKIT_QUEUE_ROOT, "pending_job.txt"), `${pendingJobLines.join("\n")}\n`, "utf8");
  fs.writeFileSync(path.join(TOOLKIT_QUEUE_ROOT, "pending_actions.txt"), `${actionLines.join("\n")}\n`, "utf8");
  fs.writeFileSync(path.join(TOOLKIT_QUEUE_ROOT, "pending_summary.txt"), `${summaryLines.join("\n")}\n`, "utf8");
  fs.writeFileSync(
    path.join(TOOLKIT_QUEUE_ROOT, "pending_context.json"),
    `${JSON.stringify(job.knowledgePack || {}, null, 2)}\n`,
    "utf8"
  );
}

function createExecutionJob(prompt) {
  const intent = parseIntent(prompt);
  const plan = buildExecutionPlan(intent);
  const knowledgePack = buildKnowledgePack(prompt, intent, plan);
  const id = `job_${Date.now()}_${crypto.randomBytes(3).toString("hex")}`;
  const jobDir = path.join(OUTPUT_ROOT, id);
  fs.mkdirSync(jobDir, { recursive: true });

  const job = {
    id,
    createdAt: new Date().toISOString(),
    status: plan.supportedByCurrentToolkit ? "planned" : "needs_review",
    intent,
    plan,
    knowledgePack,
    protocol: {
      mainline: knowledgePack.mainline || null,
      queuedActionFields: knowledgePack.queuedActionFields || [],
    },
    execution: {
      mode: "toolkit-pending",
      note: "当前作业已完成自然语言解析和步骤规划，下一步可接入 Toolkit 命令执行器。",
    },
  };

  fs.writeFileSync(path.join(jobDir, "intent.json"), JSON.stringify(intent, null, 2), "utf8");
  fs.writeFileSync(path.join(jobDir, "execution_plan.json"), JSON.stringify(plan, null, 2), "utf8");
  fs.writeFileSync(path.join(jobDir, "knowledge_pack.json"), JSON.stringify(knowledgePack, null, 2), "utf8");
  fs.writeFileSync(path.join(jobDir, "job.json"), JSON.stringify(job, null, 2), "utf8");
  writeToolkitQueue(job);

  return {
    ...job,
    paths: {
      jobDir,
      intent: path.join(jobDir, "intent.json"),
      plan: path.join(jobDir, "execution_plan.json"),
      job: path.join(jobDir, "job.json"),
      queueJob: path.join(TOOLKIT_QUEUE_ROOT, "pending_job.txt"),
      queueActions: path.join(TOOLKIT_QUEUE_ROOT, "pending_actions.txt"),
      queueSummary: path.join(TOOLKIT_QUEUE_ROOT, "pending_summary.txt"),
      queueContext: path.join(TOOLKIT_QUEUE_ROOT, "pending_context.json"),
    },
  };
}

module.exports = {
  OUTPUT_ROOT,
  TOOLKIT_QUEUE_ROOT,
  parseIntent,
  buildExecutionPlan,
  createExecutionJob,
  buildKnowledgePack,
  getPipelineCatalog,
};
