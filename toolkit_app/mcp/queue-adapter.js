"use strict";

const fs = require("fs");
const path = require("path");

const QUEUE_DIR = "D:\\PTC\\CodexToolkitBridge\\queue";
const ACTIONS_FILE = path.join(QUEUE_DIR, "pending_actions.txt");
const SUMMARY_FILE = path.join(QUEUE_DIR, "pending_summary.txt");
const DEBUG_FILE = path.join(QUEUE_DIR, "last_run_debug.txt");

function ensureQueueDir() {
  fs.mkdirSync(QUEUE_DIR, { recursive: true });
}

function formatActionLine(action, params) {
  const pairs = Object.entries(params || {})
    .filter(([, value]) => value !== undefined && value !== null && value !== "")
    .map(([key, value]) => `${key}=${value}`);
  return [`action=${action}`, ...pairs].join(";") + ";";
}

function writeActionLines(lines, summary) {
  ensureQueueDir();
  const text = `${lines.join("\n")}\n`;
  if (fs.existsSync(ACTIONS_FILE)) {
    const existing = fs.readFileSync(ACTIONS_FILE, "ascii");
    const prefix = existing.length > 0 && !existing.endsWith("\n") ? "\n" : "";
    fs.appendFileSync(ACTIONS_FILE, `${prefix}${text}`, "ascii");
  } else {
    fs.writeFileSync(ACTIONS_FILE, text, "ascii");
  }
  if (summary) {
    const summaryText = `${summary}\n`;
    if (fs.existsSync(SUMMARY_FILE)) {
      const existingSummary = fs.readFileSync(SUMMARY_FILE, "utf8");
      const prefix = existingSummary.length > 0 && !existingSummary.endsWith("\n") ? "\n" : "";
      fs.appendFileSync(SUMMARY_FILE, `${prefix}${summaryText}`, "utf8");
    } else {
      fs.writeFileSync(SUMMARY_FILE, summaryText, "utf8");
    }
  }
  return {
    queueDir: QUEUE_DIR,
    actionsFile: ACTIONS_FILE,
    summaryFile: SUMMARY_FILE,
    lines
  };
}

function readDebugTail(maxLines = 120) {
  try {
    const text = fs.readFileSync(DEBUG_FILE, "utf8");
    const lines = text.split(/\r?\n/).filter(Boolean);
    return lines.slice(-maxLines).join("\n");
  } catch {
    return "";
  }
}

module.exports = {
  QUEUE_DIR,
  ACTIONS_FILE,
  SUMMARY_FILE,
  DEBUG_FILE,
  ensureQueueDir,
  formatActionLine,
  writeActionLines,
  readDebugTail
};
