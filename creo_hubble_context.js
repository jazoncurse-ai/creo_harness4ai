const fs = require("fs");
const path = require("path");
const kb = require("./toolkit_app/knowledge_base/kb");

const WORKSPACE_ROOT = __dirname;
const KB_ROOT = path.join(WORKSPACE_ROOT, "toolkit_app", "knowledge_base");
const CAPABILITY_MAP_PATH = path.join(KB_ROOT, "capability_map.json");
const EXECUTION_LEAD = {
  canonicalName: "Darwin",
  alias: "Bohr",
  agentId: "019d1121-47d4-7560-adb7-14c29953ce95",
};

function readJsonFile(filePath) {
  const raw = fs.readFileSync(filePath, "utf8");
  return JSON.parse(raw.replace(/^\uFEFF/, ""));
}

function loadCapabilityMap() {
  return readJsonFile(CAPABILITY_MAP_PATH);
}

function inferCapabilityFamily(prompt, intent) {
  const normalized = String(prompt || "").toLowerCase();
  const base = intent?.modelIntent?.baseFeature?.kind || "";
  const features = intent?.modelIntent?.features || [];
  const hasHole = features.some((item) => item.kind === "through_hole");

  if (/bracket|支架|u型|u形|加强筋|ribs?=/.test(normalized)) {
    return "bracket_family";
  }
  if (/cylinder|圆柱|圆筒/.test(normalized)) {
    return "solid_cylinder";
  }
  if (hasHole || /through hole|通孔|钻孔|孔/.test(normalized)) {
    return "through_hole";
  }
  if (base === "block" || /block|方块|长方体|box/.test(normalized)) {
    return "solid_block";
  }
  if (/save|保存|另存/.test(normalized)) {
    return "save_model";
  }
  return "part_bootstrap";
}

function normalizeCapabilityEntry(entry) {
  return {
    intent_family: entry.intent_family,
    nl_intents: entry.nl_intents || [],
    middle_actions: entry.middle_actions || [],
    bohr_modules: entry.bohr_modules || [],
    official_basis: entry.official_basis || [],
    bridge_status: entry.bridge_status || "unknown",
    notes: entry.notes || [],
  };
}

function selectCapabilityMatches(map, family, prompt) {
  const normalizedPrompt = String(prompt || "").toLowerCase();
  return (map.capabilities || [])
    .filter((entry) => entry.intent_family === family)
    .filter((entry) => {
      if (family !== "bracket_family") {
        return true;
      }
      if (entry.middle_actions && typeof entry.middle_actions === "object" && !Array.isArray(entry.middle_actions)) {
        const ribVariant = normalizedPrompt.includes("ribs=1")
          ? "ribs=1"
          : normalizedPrompt.includes("ribs=2")
            ? "ribs=2"
            : normalizedPrompt.includes("ribs=3")
              ? "ribs=3"
              : "base";
        return Object.prototype.hasOwnProperty.call(entry.middle_actions, ribVariant);
      }
      return true;
    })
    .map(normalizeCapabilityEntry);
}

function buildKnowledgePack(prompt, intent = null, plan = null) {
  const capabilityMap = loadCapabilityMap();
  const advisor = kb.buildAutoAdvisor(prompt, { limit: 5 });
  const family = inferCapabilityFamily(prompt, intent);
  const capabilityMatches = selectCapabilityMatches(capabilityMap, family, prompt);
  const normalizedPrompt = String(prompt || "").toLowerCase();
  const routingHint =
    family === "bracket_family"
      ? normalizedPrompt.includes("ribs=3")
        ? "active_mainline"
        : normalizedPrompt.includes("ribs=2")
          ? "disabled_known_crash_path"
          : "base_or_unset"
      : "n/a";

  return {
    query: String(prompt || ""),
    capabilityFamily: family,
    routingHint,
    executionLead: EXECUTION_LEAD,
    mainline: capabilityMap.mainline || null,
    queuedActionFields: capabilityMap.queuedActionFields || [],
    intentSummary: intent
      ? {
          partName: intent.partName,
          units: intent.units,
          status: intent.status,
          modelType: intent.modelIntent?.modelType,
          baseFeature: intent.modelIntent?.baseFeature || null,
          features: intent.modelIntent?.features || [],
          issues: intent.issues || [],
        }
      : null,
    planSummary: plan
      ? {
          version: plan.version,
          supportedByCurrentToolkit: plan.supportedByCurrentToolkit,
          steps: (plan.steps || []).map((step) => ({
            id: step.id,
            action: step.action,
          })),
        }
      : null,
    officialSources: advisor.officialResults || [],
    playbooks: advisor.playbookResults || [],
    cases: advisor.caseResults || [],
    callChain: advisor.callChain || [],
    recommendations: advisor.recommendations || [],
    capabilityMap: {
      version: capabilityMap.version,
      mainline: capabilityMap.mainline || null,
      queuedActionFields: capabilityMap.queuedActionFields || [],
      routingHint,
      queue_contract: capabilityMap.queue_contract || null,
      matchedFamilies: capabilityMatches,
      sourceFiles: capabilityMap.source_files || null,
      reservedExtensions: capabilityMap.reserved_extensions || [],
    },
  };
}

function getPipelineCatalog() {
  const capabilityMap = loadCapabilityMap();
  return {
    version: capabilityMap.version,
    generatedAt: capabilityMap.generated_at,
    executionLead: EXECUTION_LEAD,
    mainline: capabilityMap.mainline || null,
    queuedActionFields: capabilityMap.queuedActionFields || [],
    layers: capabilityMap.layers,
    queueContract: capabilityMap.queue_contract,
    families: (capabilityMap.capabilities || []).map((entry) => normalizeCapabilityEntry(entry)),
    reservedExtensions: capabilityMap.reserved_extensions || [],
    sourceFiles: capabilityMap.source_files || null,
  };
}

module.exports = {
  buildKnowledgePack,
  getPipelineCatalog,
  inferCapabilityFamily,
};
