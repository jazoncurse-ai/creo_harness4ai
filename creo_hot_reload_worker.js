const fs = require("fs");
const path = require("path");

const WORKSPACE_ROOT = __dirname;
const ORCHESTRATOR_MODULE = "creo_nl_orchestrator.js";

function resolveWorkspacePath(...segments) {
  return path.join(WORKSPACE_ROOT, ...segments);
}

function purgeModuleCache(resolvedPath, visited = new Set()) {
  if (visited.has(resolvedPath)) {
    return;
  }

  visited.add(resolvedPath);
  const cached = require.cache[resolvedPath];
  if (!cached) {
    return;
  }

  for (const child of cached.children || []) {
    purgeModuleCache(child.id, visited);
  }

  delete require.cache[resolvedPath];
}

function loadFreshModule(modulePath) {
  const resolved = require.resolve(modulePath);
  purgeModuleCache(resolved);
  return require(resolved);
}

function loadFreshWorkspaceModule(...segments) {
  return loadFreshModule(resolveWorkspacePath(...segments));
}

function describeFile(filePath) {
  try {
    const stat = fs.statSync(filePath);
    return {
      path: filePath,
      exists: true,
      mtimeMs: stat.mtimeMs,
      size: stat.size,
    };
  } catch {
    return {
      path: filePath,
      exists: false,
    };
  }
}

function getOrchestratorInfo() {
  return describeFile(resolveWorkspacePath(ORCHESTRATOR_MODULE));
}

function parseArgs(argv) {
  const args = { prompt: "", promptFile: "", context: false };
  for (let index = 2; index < argv.length; index += 1) {
    const current = argv[index];
    if (current === "--prompt" || current === "-p") {
      args.prompt = argv[index + 1] || "";
      index += 1;
    } else if (current === "--prompt-file") {
      args.promptFile = argv[index + 1] || "";
      index += 1;
    } else if (current === "--context") {
      args.context = true;
    }
  }
  return args;
}

function runCli() {
  const args = parseArgs(process.argv);
  const orchestrator = loadFreshWorkspaceModule(ORCHESTRATOR_MODULE);
  let prompt = args.prompt;

  if (!prompt && args.promptFile) {
    const promptFile = path.isAbsolute(args.promptFile)
      ? args.promptFile
      : resolveWorkspacePath(args.promptFile);
    prompt = fs.existsSync(promptFile) ? fs.readFileSync(promptFile, "utf8") : "";
  }

  if (!prompt.trim()) {
    console.log(JSON.stringify({ hotReload: true, orchestrator: getOrchestratorInfo() }, null, 2));
    return;
  }

  if (args.context) {
    const intent = orchestrator.parseIntent(prompt);
    const plan = orchestrator.buildExecutionPlan(intent);
    const knowledgePack = orchestrator.buildKnowledgePack(prompt, intent, plan);
    console.log(JSON.stringify({ hotReload: true, orchestrator: getOrchestratorInfo(), intent, plan, knowledgePack }, null, 2));
    return;
  }

  const job = orchestrator.createExecutionJob(prompt);
  console.log(JSON.stringify({ hotReload: true, orchestrator: getOrchestratorInfo(), job }, null, 2));
}

module.exports = {
  WORKSPACE_ROOT,
  resolveWorkspacePath,
  loadFreshModule,
  loadFreshWorkspaceModule,
  describeFile,
  getOrchestratorInfo,
};

if (require.main === module) {
  runCli();
}
