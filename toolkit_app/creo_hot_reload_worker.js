"use strict";

const fs = require("fs");
const path = require("path");
const orchestrator = require("./creo_nl_orchestrator");

function getArg(name) {
  const idx = process.argv.indexOf(name);
  if (idx >= 0 && idx + 1 < process.argv.length) {
    return process.argv[idx + 1];
  }
  return "";
}

function main() {
  const promptFile = getArg("--prompt-file");
  const inlinePrompt = getArg("--prompt");
  const contextOnly = process.argv.includes("--context");

  let prompt = inlinePrompt.trim();
  if (!prompt && promptFile) {
    prompt = fs.readFileSync(path.resolve(promptFile), "utf8").trim();
  }
  if (!prompt) {
    prompt = orchestrator.readPromptFile();
  }

  if (!prompt) {
    throw new Error("No prompt provided.");
  }

  const job = contextOnly ? orchestrator.planPrompt(prompt) : orchestrator.createExecutionJob(prompt);
  process.stdout.write(`${JSON.stringify(job, null, 2)}\n`);
}

main();
