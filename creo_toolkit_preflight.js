#!/usr/bin/env node

const fs = require("fs");
const path = require("path");

const CREO_BASE = "D:\\PTC\\Creo10M050\\Creo 10.0.5.0";
const COMMON = path.join(CREO_BASE, "Common Files");
const TOOLKIT_ROOT = path.join(process.cwd(), "toolkit_app");
const DEFAULT_DLL = path.join(TOOLKIT_ROOT, "x86e_win64", "codex_toolkit_bridge.dll");
const DEFAULT_TEXT_DIR = path.join(TOOLKIT_ROOT, "text");
const DEFAULT_PROTK = path.join(TOOLKIT_ROOT, "protk.dat");
const DEFAULT_CONFIG_SNIPPET = path.join(TOOLKIT_ROOT, "config.pro.snippet.txt");

function parseArgs(argv) {
  const args = {
    name: "CodexToolkitBridge",
    dll: DEFAULT_DLL,
    textDir: DEFAULT_TEXT_DIR,
    output: DEFAULT_PROTK,
  };

  for (let i = 2; i < argv.length; i += 1) {
    const token = argv[i];
    if (token === "--name") args.name = argv[++i] || args.name;
    if (token === "--dll") args.dll = path.resolve(argv[++i] || args.dll);
    if (token === "--text-dir") args.textDir = path.resolve(argv[++i] || args.textDir);
    if (token === "--output") args.output = path.resolve(argv[++i] || args.output);
  }

  return args;
}

function exists(target) {
  try {
    return fs.existsSync(target);
  } catch {
    return false;
  }
}

function printCheck(label, ok, detail) {
  const mark = ok ? "[ok]" : "[missing]";
  console.log(`${mark} ${label}: ${detail}`);
}

function findCommand(name) {
  const pathEnv = process.env.PATH || "";
  const entries = pathEnv.split(path.delimiter).filter(Boolean);
  const exts = process.platform === "win32" ? [".exe", ".cmd", ".bat", ""] : [""];

  for (const entry of entries) {
    for (const ext of exts) {
      const candidate = path.join(entry, `${name}${ext}`);
      if (exists(candidate)) {
        return candidate;
      }
    }
  }

  return null;
}

function buildProtkDat(args) {
  return [
    `NAME ${args.name}`,
    "STARTUP dll",
    `EXEC_FILE ${args.dll}`,
    `TEXT_DIR ${args.textDir}`,
    "ALLOW_STOP TRUE",
    "DELAY_START FALSE",
    "REVISION CREO",
    "END",
    "",
  ].join("\n");
}

function buildConfigSnippet(args) {
  return [
    "! Add one of these lines to your config.pro",
    `protkdat ${args.output}`,
    `! toolkit_registry_file ${args.output}`,
    `! creotkdat ${args.output}`,
    "",
  ].join("\n");
}

function main() {
  const args = parseArgs(process.argv);
  const checks = [
    { label: "Creo base", ok: exists(CREO_BASE), detail: CREO_BASE },
    { label: "Toolkit headers", ok: exists(path.join(COMMON, "protoolkit", "includes")), detail: path.join(COMMON, "protoolkit", "includes") },
    { label: "Toolkit objects", ok: exists(path.join(COMMON, "x86e_win64", "obj")), detail: path.join(COMMON, "x86e_win64", "obj") },
    { label: "CreoJS runtime", ok: exists(path.join(COMMON, "apps", "creojs", "creojsweb", "creojs.js")), detail: path.join(COMMON, "apps", "creojs", "creojsweb", "creojs.js") },
    { label: "protk_unlock", ok: exists(path.join(COMMON, "x86e_win64", "obj", "protk_unlock.exe")), detail: path.join(COMMON, "x86e_win64", "obj", "protk_unlock.exe") },
    { label: "cl.exe", ok: Boolean(findCommand("cl")), detail: findCommand("cl") || "Not found in current PATH" },
    { label: "Candidate DLL", ok: exists(args.dll), detail: args.dll },
    { label: "Text dir", ok: exists(args.textDir), detail: args.textDir },
  ];

  console.log("Creo Pro/TOOLKIT preflight");
  console.log("=".repeat(32));
  checks.forEach((item) => printCheck(item.label, item.ok, item.detail));

  const protkDat = buildProtkDat(args);
  const configSnippet = buildConfigSnippet(args);
  fs.mkdirSync(path.dirname(args.output), { recursive: true });
  fs.writeFileSync(args.output, protkDat, "utf8");
  fs.writeFileSync(DEFAULT_CONFIG_SNIPPET, configSnippet, "utf8");

  console.log("");
  console.log(`Generated registration file: ${args.output}`);
  console.log(`Generated config.pro snippet: ${DEFAULT_CONFIG_SNIPPET}`);
  console.log("");
  console.log("Next steps:");
  console.log("1. Compile the Toolkit DLL in toolkit_app/src so it exports user_initialize and user_terminate.");
  console.log(`2. Point EXEC_FILE in ${args.output} to that built DLL.`);
  console.log("3. In Creo, load the app through Auxiliary Applications or register it from config.pro.");
  console.log("4. Use creo_nl_bridge.js meanwhile if you only need template-driven parameter edits.");
}

main();
