const express = require("express");
const WebSocket = require("ws");
const http = require("http");
const path = require("path");
const fs = require("fs");

let koffi = null;
try {
  koffi = require("koffi");
} catch (error) {
  // Keep running without native probing support.
}

const DEFAULT_PORT = Number(process.env.CREO_BRIDGE_PORT || 3000);
const CREO_BASE = "D:\\PTC\\Creo10M050\\Creo 10.0.5.0";
const CREO_COMMON = path.join(CREO_BASE, "Common Files");
const CREO_OBJ = path.join(CREO_COMMON, "x86e_win64", "obj");
const CREO_LIB = path.join(CREO_COMMON, "x86e_win64", "lib");
const CREOJS_WEB = path.join(CREO_COMMON, "apps", "creojs", "creojsweb");
const RUNNER_HTML = path.join(process.cwd(), "creo_output", "creo_runner.html");
const WORKSPACE_PROTK = path.join(process.cwd(), "toolkit_app", "protk.dat");
const SYSTEM_PROTK = "D:\\PTC\\Protk.dat";

function fileExists(target) {
  try {
    return fs.existsSync(target);
  } catch {
    return false;
  }
}

function buildCandidateList() {
  return [
    {
      label: "otk_browser_creojs.dll",
      path: path.join(CREO_OBJ, "otk_browser_creojs.dll"),
      exportedFunctions: ["pfcCreate", "pfcGetCurrentSession"],
      expectedUse: "CreoJS browser runtime, not Pro/TOOLKIT modeling entry points",
    },
    {
      label: "otk.dll",
      path: path.join(CREO_LIB, "otk.dll"),
      exportedFunctions: [],
      expectedUse: "OTK runtime dependency",
    },
    {
      label: "workspace Pro/TOOLKIT registration",
      path: WORKSPACE_PROTK,
      exportedFunctions: [],
      expectedUse: "Generated registration file for this workspace",
    },
    {
      label: "system Pro/TOOLKIT registration",
      path: SYSTEM_PROTK,
      exportedFunctions: [],
      expectedUse: "Creo loads custom toolkit apps through protk.dat/creotk.dat",
    },
  ];
}

function parseRegistrationFile(registrationPath) {
  if (!fileExists(registrationPath)) {
    return null;
  }

  const content = fs.readFileSync(registrationPath, "utf8");
  const lines = content.split(/\r?\n/);
  const data = { path: registrationPath };

  lines.forEach((line) => {
    const trimmed = line.trim();
    if (!trimmed) return;

    const spaceIndex = trimmed.indexOf(" ");
    const key = (spaceIndex === -1 ? trimmed : trimmed.slice(0, spaceIndex)).toUpperCase();
    const value = spaceIndex === -1 ? "" : trimmed.slice(spaceIndex + 1).trim();

    if (key === "NAME") data.name = value;
    if (key === "EXEC_FILE") data.execFile = value;
    if (key === "TEXT_DIR") data.textDir = value;
  });

  data.execFileExists = Boolean(data.execFile && fileExists(data.execFile));
  data.textDirExists = Boolean(data.textDir && fileExists(data.textDir));
  return data;
}

function withCreoPathEnv(callback) {
  const previousPath = process.env.PATH || "";
  process.env.PATH = `${CREO_LIB};${CREO_OBJ};${previousPath}`;
  try {
    return callback();
  } finally {
    process.env.PATH = previousPath;
  }
}

function probeNativeLibrary(candidate) {
  if (!koffi) {
    return {
      ok: false,
      reason: "koffi not installed",
    };
  }

  if (!fileExists(candidate.path)) {
    return {
      ok: false,
      reason: "file missing",
    };
  }

  return withCreoPathEnv(() => {
    try {
      const library = koffi.load(candidate.path);
      const exportsReport = candidate.exportedFunctions.map((name) => {
        try {
          library.func(`void ${name}(void)`);
          return { name, ok: true };
        } catch (error) {
          return { name, ok: false, error: error.message };
        }
      });

      return {
        ok: true,
        exportsReport,
      };
    } catch (error) {
      return {
        ok: false,
        reason: error.message,
      };
    }
  });
}

function buildDiagnostics() {
  const candidates = buildCandidateList().map((candidate) => {
    const exists = fileExists(candidate.path);
    const probe = candidate.path.toLowerCase().endsWith(".dll")
      ? probeNativeLibrary(candidate)
      : { ok: exists, reason: exists ? "registration file present" : "registration file missing" };

    return {
      ...candidate,
      exists,
      probe,
    };
  });

  const creoJsReady = fileExists(path.join(CREOJS_WEB, "creojs.js")) && fileExists(RUNNER_HTML);
  const workspaceRegistration = parseRegistrationFile(WORKSPACE_PROTK);
  const systemRegistration = parseRegistrationFile(SYSTEM_PROTK);
  const toolkitRegistered = Boolean(
    workspaceRegistration &&
      workspaceRegistration.execFileExists &&
      workspaceRegistration.textDirExists
  );

  let mode = "unavailable";
  let summary = "No supported Creo bridge is ready yet.";

  if (creoJsReady) {
    mode = "creojs-template";
    summary = "CreoJS template workflow is available. Open the generated runner inside Creo's browser runtime.";
  }

  if (workspaceRegistration && !toolkitRegistered) {
    mode = "toolkit-scaffold";
    summary = "A workspace protk.dat exists, but the real Toolkit DLL/text directory are not ready yet.";
  }

  if (toolkitRegistered) {
    mode = "toolkit-registered";
    summary = "A Pro/TOOLKIT registration file exists. The custom DLL still needs to be verified inside Creo.";
  }

  return {
    checkedAt: new Date().toISOString(),
    mode,
    summary,
    creo: {
      baseDir: CREO_BASE,
      creoJsWebDir: CREOJS_WEB,
      runnerHtml: RUNNER_HTML,
      creoJsReady,
      toolkitRegistered,
      workspaceRegistration,
      systemRegistration,
    },
    ffi: {
      available: Boolean(koffi),
      note: "Native DLL probing is for diagnostics only. Official modeling automation should use CreoJS supported APIs or a registered Pro/TOOLKIT app.",
    },
    candidates,
    recommendations: [
      "Do not call ProMdlNew from otk_browser_creojs.dll; that DLL does not export Pro/TOOLKIT modeling functions.",
      "If you want official API modeling, compile a real Pro/TOOLKIT DLL/EXE and register it with protk.dat or creotk.dat.",
      "If you want something usable right now, keep using creo_nl_bridge.js to drive a Creo-native template through supported CreoJS dimension APIs.",
    ],
  };
}

class CreoBridgeServer {
  constructor(port = DEFAULT_PORT) {
    this.port = port;
    this.app = express();
    this.server = http.createServer(this.app);
    this.wss = new WebSocket.Server({ server: this.server });
    this.setupMiddleware();
    this.setupRoutes();
    this.setupWebSocket();
  }

  setupMiddleware() {
    this.app.use(express.json());
    this.app.use(express.static(path.join(__dirname, "public")));
    this.app.use((req, res, next) => {
      console.log(`${new Date().toISOString()} ${req.method} ${req.url}`);
      next();
    });
  }

  setupRoutes() {
    this.app.get("/", (req, res) => {
      res.sendFile(path.join(__dirname, "public", "index.html"));
    });

    this.app.get("/api/health", (req, res) => {
      const diagnostics = buildDiagnostics();
      res.json({
        status: diagnostics.mode === "unavailable" ? "degraded" : "ok",
        ...diagnostics,
      });
    });

    this.app.get("/api/diagnostics", (req, res) => {
      res.json(buildDiagnostics());
    });

    this.app.post("/api/creo/connect", (req, res) => {
      const diagnostics = buildDiagnostics();
      res.status(diagnostics.mode === "unavailable" ? 503 : 200).json({
        success: diagnostics.mode !== "unavailable",
        diagnostics,
      });
    });

    const unsupported = (req, res) => {
      res.status(501).json({
        success: false,
        error: "Direct Node -> DLL modeling calls are disabled.",
        recommendation:
          "Use creo_nl_bridge.js for the supported CreoJS template workflow, or build/register a Pro/TOOLKIT app first.",
      });
    };

    this.app.post("/api/part/new", unsupported);
    this.app.post("/api/feature/extrude", unsupported);
    this.app.post("/api/model/save", unsupported);
    this.app.post("/api/creo/disconnect", (req, res) => {
      res.json({ success: true, message: "No persistent native session is held by this bridge." });
    });
  }

  setupWebSocket() {
    this.wss.on("connection", (ws) => {
      ws.send(
        JSON.stringify({
          type: "welcome",
          diagnostics: buildDiagnostics(),
        })
      );

      ws.on("message", () => {
        ws.send(
          JSON.stringify({
            type: "unsupported",
            error: "WebSocket modeling commands are disabled until a real Pro/TOOLKIT app exists.",
          })
        );
      });
    });
  }

  start() {
    this.server.on("error", (error) => {
      console.error(`Creo bridge failed to start: ${error.message}`);
    });

    this.server.listen(this.port, () => {
      console.log(`Creo Bridge Server listening on http://localhost:${this.port}`);
      console.log("Use /api/diagnostics to inspect supported integration paths.");
    });
  }
}

function main() {
  const server = new CreoBridgeServer(DEFAULT_PORT);
  server.start();
}

if (require.main === module) {
  main();
}

module.exports = {
  CreoBridgeServer,
  buildDiagnostics,
};
