#!/usr/bin/env node

const fs = require("fs");
const path = require("path");

const DEFAULT_TRAIL_DIR = "D:\\PTC\\CONFIG-MI-STD\\trail";
const DEFAULT_OUTPUT = path.join(process.cwd(), "creo_output", "captured_macro.txt");

function parseArgs(argv) {
  const args = {
    trailDir: DEFAULT_TRAIL_DIR,
    trailFile: "",
    output: DEFAULT_OUTPUT,
    start: "ProCmdFtExtrude",
    end: "ODUI session finished.",
    includeContextBefore: 3,
    includeContextAfter: 20,
  };

  for (let i = 2; i < argv.length; i += 1) {
    const current = argv[i];
    if (current === "--trail-dir") {
      args.trailDir = argv[i + 1] || args.trailDir;
      i += 1;
    } else if (current === "--trail-file") {
      args.trailFile = argv[i + 1] || "";
      i += 1;
    } else if (current === "--output" || current === "-o") {
      args.output = path.resolve(argv[i + 1] || args.output);
      i += 1;
    } else if (current === "--start") {
      args.start = argv[i + 1] || args.start;
      i += 1;
    } else if (current === "--end") {
      args.end = argv[i + 1] || args.end;
      i += 1;
    }
  }

  return args;
}

function latestTrailFile(trailDir) {
  const files = fs
    .readdirSync(trailDir)
    .filter((name) => name.startsWith("trail.txt."))
    .map((name) => {
      const fullPath = path.join(trailDir, name);
      return {
        fullPath,
        stats: fs.statSync(fullPath),
      };
    })
    .filter((entry) => entry.stats.size > 0)
    .sort((a, b) => b.stats.mtimeMs - a.stats.mtimeMs);

  if (files.length === 0) {
    throw new Error(`No non-empty trail files found in ${trailDir}`);
  }

  return files[0].fullPath;
}

function captureSection(lines, startPattern, endPattern, before, after) {
  const startIndex = lines.findIndex((line) => line.includes(startPattern));
  if (startIndex === -1) {
    throw new Error(`Start pattern not found: ${startPattern}`);
  }

  let endIndex = lines.findIndex((line, index) => index > startIndex && line.includes(endPattern));
  if (endIndex === -1) {
    endIndex = Math.min(lines.length - 1, startIndex + 300);
  } else {
    endIndex = Math.min(lines.length - 1, endIndex + after);
  }

  const sliceStart = Math.max(0, startIndex - before);
  return {
    startIndex,
    endIndex,
    lines: lines.slice(sliceStart, endIndex + 1),
  };
}

function main() {
  const args = parseArgs(process.argv);
  const targetTrail = args.trailFile ? path.resolve(args.trailFile) : latestTrailFile(args.trailDir);
  const lines = fs.readFileSync(targetTrail, "utf8").split(/\r?\n/);
  const captured = captureSection(
    lines,
    args.start,
    args.end,
    args.includeContextBefore,
    args.includeContextAfter
  );

  fs.mkdirSync(path.dirname(args.output), { recursive: true });
  fs.writeFileSync(args.output, captured.lines.join("\n"), "utf8");

  console.log(`Trail file: ${targetTrail}`);
  console.log(`Captured lines: ${captured.startIndex + 1}-${captured.endIndex + 1}`);
  console.log(`Output: ${args.output}`);
}

main();
