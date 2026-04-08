"use strict";

const express = require("express");
const { getCoreCreoToolDefinitions } = require("./tool-registry.js");
const { ACTIONS_FILE, DEBUG_FILE, readDebugTail } = require("./queue-adapter.js");
const { PROFILE_LLM_PIPELINE_VERSION } = require("./profile-llm.js");

const PORT = Number(process.env.CREO_HTTP_SHELL_PORT || 39123);

function buildApp() {
  const app = express();
  const tools = getCoreCreoToolDefinitions();

  app.use(express.json());

  app.get("/health", (_req, res) => {
    res.json({
      ok: true,
      service: "creo-http-shell",
      profileLlmPipelineVersion: PROFILE_LLM_PIPELINE_VERSION,
      actionsFile: ACTIONS_FILE,
      debugFile: DEBUG_FILE
    });
  });

  app.get("/tools", (_req, res) => {
    const payload = Object.entries(tools).map(([name, definition]) => ({
      name,
      title: definition.title,
      description: definition.description,
      inputSchema: definition.inputSchema.toJSON()
    }));
    res.json({ tools: payload });
  });

  app.post("/tools/:name", async (req, res) => {
    const definition = tools[req.params.name];
    if (!definition) {
      res.status(404).json({
        ok: false,
        error: `Unknown tool: ${req.params.name}`
      });
      return;
    }

    try {
      const parsed = definition.inputSchema.parse(req.body || {});
      const result = await definition.run(parsed);
      res.json({
        ok: true,
        tool: req.params.name,
        result: result.structuredContent
      });
    } catch (error) {
      res.status(400).json({
        ok: false,
        tool: req.params.name,
        error: error && error.message ? error.message : String(error),
        lastDebugTail: readDebugTail(30)
      });
    }
  });

  return app;
}

function main() {
  const app = buildApp();
  app.listen(PORT, "127.0.0.1", () => {
    console.log(`[creo-http-shell] listening on http://127.0.0.1:${PORT}`);
  });
}

if (require.main === module) {
  main();
}

module.exports = {
  buildApp
};
