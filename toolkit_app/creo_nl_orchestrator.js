"use strict";

const fs = require("fs");
const path = require("path");

const ROOT = __dirname;
const QUEUE_DIR = "D:\\PTC\\CodexToolkitBridge\\queue";
const ACTIONS_FILE = path.join(QUEUE_DIR, "pending_actions.txt");
const CONTEXT_FILE = path.join(QUEUE_DIR, "pending_context.json");
const PROMPT_FILE = path.join(QUEUE_DIR, "pending_prompt.txt");
const CAPABILITY_MAP_FILE = path.join(ROOT, "knowledge_base", "capability_map.json");

function ensureQueueDir() {
  fs.mkdirSync(QUEUE_DIR, { recursive: true });
}

function readCapabilityMap() {
  try {
    return JSON.parse(fs.readFileSync(CAPABILITY_MAP_FILE, "utf8"));
  } catch {
    return {
      version: "fallback",
      execution_lead: { canonical_name: "Darwin", alias: "Bohr" },
      mainline: { activeBracketRibRoute: "ribs=3" },
      capabilities: []
    };
  }
}

function slugify(name) {
  return String(name || "demo_model")
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, "_")
    .replace(/^_+|_+$/g, "") || "demo_model";
}

function parseNumber(prompt, patterns, fallback) {
  for (const pattern of patterns) {
    const match = prompt.match(pattern);
    if (match) {
      const value = Number(match[1]);
      if (!Number.isNaN(value)) return value;
    }
  }
  return fallback;
}

function includesAny(text, words) {
  return words.some((w) => text.includes(w));
}

function parsePrompt(prompt) {
  const raw = String(prompt || "").trim();
  const text = raw.toLowerCase();
  const modifyCurrent = includesAny(text, [
    "当前模型",
    "当前零件",
    "修改当前",
    "在当前",
    "modify current",
    "active model",
    "current model",
    "current part"
  ]);

  const intent = {
    prompt: raw,
    modifyCurrent,
    family: "block",
    features: []
  };

  if (includesAny(text, ["手机", "phone", "iphone"])) {
    intent.family = "phone";
  } else if (includesAny(text, ["支架", "bracket"])) {
    intent.family = "bracket";
  } else if (includesAny(text, ["圆柱", "cylinder"])) {
    intent.family = "cylinder";
  } else if (includesAny(text, ["分析当前模型", "analyze current", "读取当前模型", "分析模型"])) {
    intent.family = "analyze";
  }

  if (includesAny(text, ["孔", "hole"])) intent.features.push("hole");
  if (includesAny(text, ["槽", "slot"])) intent.features.push("slot");
  if (includesAny(text, ["圆角", "round", "fillet"])) intent.features.push("round");
  if (includesAny(text, ["倒角", "chamfer", "bevel"])) intent.features.push("chamfer");
  if (includesAny(text, ["分析", "analyze"])) intent.features.push("analyze");

  intent.dimensions = {
    length: parseNumber(text, [/length\s*=?\s*(\d+(\.\d+)?)/, /长\s*([0-9]+(?:\.[0-9]+)?)/, /(\d+(?:\.\d+)?)x\d+(?:\.\d+)?x\d+(?:\.\d+)?/], intent.family === "phone" ? 152 : 120),
    width: parseNumber(text, [/width\s*=?\s*(\d+(\.\d+)?)/, /宽\s*([0-9]+(?:\.[0-9]+)?)/, /\d+(?:\.\d+)?x(\d+(?:\.\d+)?)x\d+(?:\.\d+)?/], intent.family === "phone" ? 72 : 80),
    height: parseNumber(text, [/height\s*=?\s*(\d+(\.\d+)?)/, /高\s*([0-9]+(?:\.[0-9]+)?)/, /\d+(?:\.\d+)?x\d+(?:\.\d+)?x(\d+(?:\.\d+)?)/], intent.family === "phone" ? 8 : 20)
  };

  intent.holeDiameter = parseNumber(text, [/hole[^0-9]*(\d+(\.\d+)?)/, /孔[^0-9]*([0-9]+(?:\.[0-9]+)?)/, /直径\s*([0-9]+(?:\.[0-9]+)?)/], 8);
  intent.slotLength = parseNumber(text, [/slot[^0-9]*(\d+(\.\d+)?)/, /槽长\s*([0-9]+(?:\.[0-9]+)?)/], 40);
  intent.slotWidth = parseNumber(text, [/slot_width\s*=?\s*(\d+(\.\d+)?)/, /槽宽\s*([0-9]+(?:\.[0-9]+)?)/], 12);
  intent.roundRadius = parseNumber(text, [/round[^0-9]*(\d+(\.\d+)?)/, /圆角[^0-9]*([0-9]+(?:\.[0-9]+)?)/, /半径\s*([0-9]+(?:\.[0-9]+)?)/], 1);
  intent.chamferSize = parseNumber(text, [/chamfer[^0-9]*(\d+(\.\d+)?)/, /倒角[^0-9]*([0-9]+(?:\.[0-9]+)?)/], 1);

  intent.camera = {
    length: parseNumber(text, [/camera_length\s*=?\s*(\d+(\.\d+)?)/, /相机岛长\s*([0-9]+(?:\.[0-9]+)?)/], 24),
    width: parseNumber(text, [/camera_width\s*=?\s*(\d+(\.\d+)?)/, /相机岛宽\s*([0-9]+(?:\.[0-9]+)?)/], 12),
    height: parseNumber(text, [/camera_height\s*=?\s*(\d+(\.\d+)?)/, /相机岛高\s*([0-9]+(?:\.[0-9]+)?)/], 2)
  };

  return intent;
}

function buildKnowledgePack(prompt, intent) {
  const capabilityMap = readCapabilityMap();
  return {
    query: prompt,
    intent,
    executionLead: capabilityMap.execution_lead,
    mainline: capabilityMap.mainline,
    queuedActionFields: capabilityMap.queuedActionFields || [],
    constraints: [
      "Do not require Creo restart for planner-side changes.",
      "Use only current execution-layer capabilities.",
      "Prefer stable ready capabilities over experimental ones."
    ]
  };
}

function planPrompt(prompt) {
  const intent = parsePrompt(prompt);
  const partName = slugify(
    intent.family === "phone" ? "demo_phone_frontend" :
    intent.family === "bracket" ? "demo_bracket_frontend" :
    intent.family === "cylinder" ? "demo_cylinder_frontend" :
    "demo_model_frontend"
  );

  const steps = [];

  if (intent.features.includes("analyze")) {
    steps.push("action=analyze_current_solid");
  }

  if (!intent.modifyCurrent && intent.family !== "analyze") {
    steps.push(`action=create_part;name=${partName}`);
  }

  if (!intent.modifyCurrent) {
    if (intent.family === "phone") {
      steps.push(
        `action=create_phone;length=${intent.dimensions.length};width=${intent.dimensions.width};thickness=${intent.dimensions.height};camera_length=${intent.camera.length};camera_width=${intent.camera.width};camera_height=${intent.camera.height}`
      );
    } else if (intent.family === "bracket") {
      steps.push(
        `action=create_bracket;length=${intent.dimensions.length};width=${intent.dimensions.width};height=${intent.dimensions.height}`
      );
    } else if (intent.family === "cylinder") {
      steps.push(
        `action=create_cylinder;diameter=${intent.dimensions.width};height=${intent.dimensions.height}`
      );
    } else if (intent.family !== "analyze") {
      steps.push(
        `action=create_block;length=${intent.dimensions.length};width=${intent.dimensions.width};height=${intent.dimensions.height}`
      );
    }
  }

  if (intent.features.includes("hole")) {
    steps.push(`action=create_through_hole;diameter=${intent.holeDiameter};placement=center`);
  }
  if (intent.features.includes("slot")) {
    steps.push(`action=cut_slot;slot_length=${intent.slotLength};slot_width=${intent.slotWidth};placement=center`);
  }
  if (intent.features.includes("round")) {
    steps.push(`action=round_edge;radius=${intent.roundRadius}`);
  }
  if (intent.features.includes("chamfer")) {
    steps.push(`action=chamfer_edge;size=${intent.chamferSize}`);
  }

  if (intent.family !== "analyze" || intent.features.length > 0) {
    steps.push(`action=save_model;suggestedName=${partName}`);
  }

  return {
    prompt,
    intent,
    partName,
    steps,
    knowledgePack: buildKnowledgePack(prompt, intent)
  };
}

function writeExecutionFiles(job) {
  ensureQueueDir();
  fs.writeFileSync(ACTIONS_FILE, `${job.steps.join("\n")}\n`, "ascii");
  fs.writeFileSync(CONTEXT_FILE, JSON.stringify(job, null, 2), "utf8");
  return {
    actionsFile: ACTIONS_FILE,
    contextFile: CONTEXT_FILE,
    stepCount: job.steps.length
  };
}

function createExecutionJob(prompt) {
  const job = planPrompt(prompt);
  const files = writeExecutionFiles(job);
  return { ...job, files };
}

function readPromptFile() {
  if (!fs.existsSync(PROMPT_FILE)) return "";
  return fs.readFileSync(PROMPT_FILE, "utf8").trim();
}

module.exports = {
  ACTIONS_FILE,
  CONTEXT_FILE,
  PROMPT_FILE,
  readCapabilityMap,
  parsePrompt,
  planPrompt,
  buildKnowledgePack,
  writeExecutionFiles,
  createExecutionJob,
  readPromptFile
};
