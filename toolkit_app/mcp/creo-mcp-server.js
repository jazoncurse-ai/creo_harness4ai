"use strict";

const { McpServer } = require("@modelcontextprotocol/sdk/server/mcp.js");
const { StdioServerTransport } = require("@modelcontextprotocol/sdk/server/stdio.js");
const { registerCoreCreoTools } = require("./tool-registry.js");

function createCreoMcpServer() {
  const server = new McpServer({
    name: "creo-toolkit-bridge",
    version: "0.1.0"
  });

  registerCoreCreoTools(server);
  return server;
}

async function main() {
  const server = createCreoMcpServer();
  const transport = new StdioServerTransport();
  await server.connect(transport);
}

if (require.main === module) {
  main().catch((error) => {
    console.error("[creo-mcp-server] fatal:", error);
    process.exit(1);
  });
}

module.exports = {
  createCreoMcpServer
};
