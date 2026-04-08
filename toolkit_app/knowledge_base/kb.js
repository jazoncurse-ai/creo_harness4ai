#!/usr/bin/env node

const fs = require("fs");
const path = require("path");
const crypto = require("crypto");

const WORKSPACE_ROOT = path.resolve(__dirname, "..", "..");
const TOOLKIT_APP_ROOT = path.resolve(__dirname, "..");
const KB_ROOT = __dirname;
const DEFAULT_SOURCE_ROOTS = [
  {
    label: "ptc_protoolkit",
    root: "D:\\PTC\\Creo10M050\\Creo 10.0.5.0\\Common Files\\protoolkit",
  },
  {
    label: "media_extract",
    root: path.join(TOOLKIT_APP_ROOT, "media_extract"),
  },
  {
    label: "workspace_docs",
    root: path.join(TOOLKIT_APP_ROOT, "RUNBOOK.md"),
  },
  {
    label: "workspace_readme",
    root: path.join(TOOLKIT_APP_ROOT, "README.md"),
  },
  {
    label: "playbooks",
    root: path.join(KB_ROOT, "playbooks"),
  },
  {
    label: "cases",
    root: path.join(KB_ROOT, "cases"),
  },
];

const DIRS = {
  raw: path.join(KB_ROOT, "docs_raw"),
  parsed: path.join(KB_ROOT, "docs_parsed"),
  index: path.join(KB_ROOT, "index"),
  playbooks: path.join(KB_ROOT, "playbooks"),
  cases: path.join(KB_ROOT, "cases"),
};

const TEXT_EXTENSIONS = new Set([
  ".c",
  ".h",
  ".hpp",
  ".hh",
  ".cpp",
  ".cc",
  ".txt",
  ".md",
  ".markdown",
  ".html",
  ".htm",
  ".xml",
  ".json",
  ".csv",
  ".pro",
  ".dat",
  ".mnu",
  ".ini",
  ".cfg",
  ".bat",
  ".ps1",
  ".sln",
  ".vcxproj",
  ".filters",
  ".user",
]);

const SKIP_DIRS = new Set([
  ".git",
  ".vs",
  "node_modules",
  "x86e_win64",
  "obj",
  "Debug",
  "Release",
  "creo_output",
  "dist",
  "build",
  "__pycache__",
]);

function ensureDir(dir) {
  fs.mkdirSync(dir, { recursive: true });
}

function exists(target) {
  try {
    return fs.existsSync(target);
  } catch {
    return false;
  }
}

function safeName(value, fallback = "item") {
  const text = String(value || "")
    .trim()
    .toLowerCase()
    .replace(/[^a-z0-9_\-\u4e00-\u9fa5]+/g, "_")
    .replace(/^_+|_+$/g, "");
  return text || fallback;
}

function normalizeNewlines(text) {
  return String(text || "").replace(/\r\n/g, "\n").replace(/\r/g, "\n");
}

function sha1(text) {
  return crypto.createHash("sha1").update(text).digest("hex");
}

function decodeHtmlEntities(text) {
  const named = {
    amp: "&",
    lt: "<",
    gt: ">",
    quot: '"',
    apos: "'",
    nbsp: " ",
  };
  return String(text || "").replace(/&(#x?[0-9a-fA-F]+|[a-zA-Z]+);/g, (match, entity) => {
    if (entity[0] === "#") {
      const isHex = entity[1] === "x" || entity[1] === "X";
      const value = parseInt(entity.slice(isHex ? 2 : 1), isHex ? 16 : 10);
      if (!Number.isFinite(value)) return match;
      return String.fromCodePoint(value);
    }
    return Object.prototype.hasOwnProperty.call(named, entity) ? named[entity] : match;
  });
}

function readTextFile(filePath) {
  const buffer = fs.readFileSync(filePath);
  if (buffer.length === 0) return "";

  if (buffer.length >= 2 && buffer[0] === 0xff && buffer[1] === 0xfe) {
    return normalizeNewlines(buffer.slice(2).toString("utf16le"));
  }
  if (buffer.length >= 2 && buffer[0] === 0xfe && buffer[1] === 0xff) {
    const swapped = Buffer.from(buffer.slice(2));
    for (let i = 0; i + 1 < swapped.length; i += 2) {
      const first = swapped[i];
      swapped[i] = swapped[i + 1];
      swapped[i + 1] = first;
    }
    return normalizeNewlines(swapped.toString("utf16le"));
  }
  if (buffer.length >= 3 && buffer[0] === 0xef && buffer[1] === 0xbb && buffer[2] === 0xbf) {
    return normalizeNewlines(buffer.slice(3).toString("utf8"));
  }

  const utf8 = normalizeNewlines(buffer.toString("utf8"));
  const replacementCount = (utf8.match(/\uFFFD/g) || []).length;
  if (replacementCount > Math.max(4, Math.floor(utf8.length / 1000))) {
    return normalizeNewlines(buffer.toString("latin1"));
  }
  return utf8;
}

function stripHtml(html) {
  let text = normalizeNewlines(html);
  let title = "";

  const titleMatch = text.match(/<title[^>]*>([\s\S]*?)<\/title>/i);
  if (titleMatch) {
    title = decodeHtmlEntities(titleMatch[1].replace(/\s+/g, " ").trim());
  }

  text = text
    .replace(/<script[\s\S]*?<\/script>/gi, " ")
    .replace(/<style[\s\S]*?<\/style>/gi, " ")
    .replace(/<noscript[\s\S]*?<\/noscript>/gi, " ")
    .replace(/<!--[\s\S]*?-->/g, " ");

  text = text
    .replace(/<\s*br\s*\/?\s*>/gi, "\n")
    .replace(/<\s*\/\s*(p|div|li|tr|table|h[1-6]|pre|code|ul|ol)\s*>/gi, "\n")
    .replace(/<\s*(p|div|li|tr|table|h[1-6]|pre|code|ul|ol)[^>]*>/gi, "\n")
    .replace(/<\s*td[^>]*>/gi, "\t")
    .replace(/<[^>]+>/g, " ");

  text = decodeHtmlEntities(text);
  text = text.replace(/\u00a0/g, " ");
  text = text.replace(/[ \t]+\n/g, "\n");
  text = text.replace(/\n{3,}/g, "\n\n");
  text = text.replace(/[ \t]{2,}/g, " ");
  return { title, text: text.trim() };
}

function isTextFile(filePath) {
  const ext = path.extname(filePath).toLowerCase();
  return TEXT_EXTENSIONS.has(ext) || ext === "";
}

function isSkippableDir(name) {
  return SKIP_DIRS.has(name);
}

function walkFiles(rootPath, visitor) {
  if (!exists(rootPath)) return;
  const stat = fs.statSync(rootPath);
  if (stat.isFile()) {
    visitor(rootPath);
    return;
  }

  const stack = [rootPath];
  while (stack.length > 0) {
    const current = stack.pop();
    let entries = [];
    try {
      entries = fs.readdirSync(current, { withFileTypes: true });
    } catch {
      continue;
    }
    for (const entry of entries) {
      const next = path.join(current, entry.name);
      if (entry.isDirectory()) {
        if (!isSkippableDir(entry.name)) {
          stack.push(next);
        }
      } else if (entry.isFile()) {
        visitor(next);
      }
    }
  }
}

function collectSourceFiles(sourceRoots) {
  const files = [];
  for (const source of sourceRoots) {
    if (!exists(source.root)) continue;
    walkFiles(source.root, (filePath) => {
      if (isTextFile(filePath)) {
        files.push({
          sourceLabel: source.label,
          sourceRoot: source.root,
          sourcePath: filePath,
        });
      }
    });
  }
  return files;
}

function relFromRoot(rootPath, filePath) {
  const relative = path.relative(rootPath, filePath);
  return relative || path.basename(filePath);
}

function rootLabelFor(rootPath) {
  const normalized = rootPath.replace(/[:\\\/]+/g, "_");
  return safeName(normalized, "root");
}

function targetPathFor(baseDir, sourceLabel, rootPath, filePath, extensionOverride) {
  const relative = relFromRoot(rootPath, filePath);
  const parsed = path.parse(relative);
  const normalizedRoot = safeName(sourceLabel, "source");
  const safeRelative = parsed.dir
    .split(path.sep)
    .filter(Boolean)
    .map((segment) => safeName(segment, "dir"))
    .join(path.sep);
  const baseName = safeName(parsed.name, "file");
  const ext = extensionOverride !== undefined ? extensionOverride : parsed.ext || "";
  const target = safeRelative
    ? path.join(baseDir, normalizedRoot, safeRelative, `${baseName}${ext}`)
    : path.join(baseDir, normalizedRoot, `${baseName}${ext}`);
  return target;
}

function inferKind(filePath) {
  const ext = path.extname(filePath).toLowerCase();
  if (ext === ".html" || ext === ".htm" || ext === ".md" || ext === ".txt" || ext === ".json" || ext === ".xml") {
    return "doc";
  }
  return "code";
}

function inferTitle(filePath, content, htmlTitle) {
  if (htmlTitle) return htmlTitle;
  const lines = normalizeNewlines(content).split("\n");
  for (const rawLine of lines.slice(0, 40)) {
    const line = rawLine.trim();
    if (!line) continue;
    if (/^#+\s+/.test(line)) {
      return line.replace(/^#+\s+/, "").trim();
    }
    if (/^title\s*[:=]/i.test(line)) {
      return line.replace(/^title\s*[:=]/i, "").trim();
    }
    const functionMatch = line.match(/FUNCTION\s*:\s*(.+)$/i);
    if (functionMatch) return functionMatch[1].trim();
    if (/^\/\*/.test(line) && line.length > 4) {
      return line.replace(/^\/\*\s*/, "").replace(/\*\/\s*$/, "").trim();
    }
    if (!/^#include\s+</i.test(line) && !/^\/\//.test(line) && !/^\/\*/.test(line)) {
      return line.slice(0, 120);
    }
  }
  return path.basename(filePath);
}

function splitIntoChunks(content, filePath, title, kind) {
  const lines = normalizeNewlines(content).split("\n");
  const chunks = [];
  let buffer = [];
  let startLine = 1;

  function pushChunk(endLine) {
    const text = buffer.join("\n").trim();
    if (text) {
      chunks.push({
        title,
        text,
        startLine,
        endLine,
      });
    }
    buffer = [];
    startLine = endLine + 1;
  }

  for (let index = 0; index < lines.length; index += 1) {
    const line = lines[index];
    const trimmed = line.trim();
    const currentLine = index + 1;

    if (kind === "code" && /FUNCTION\s*:\s*/i.test(line) && buffer.length > 0) {
      pushChunk(currentLine - 1);
    }

    if (!trimmed && buffer.length > 0) {
      pushChunk(currentLine - 1);
      continue;
    }

    buffer.push(line);

    const currentSize = buffer.join("\n").length;
    if (currentSize > 4500 || buffer.length >= 90) {
      pushChunk(currentLine);
    }
  }

  if (buffer.length > 0) {
    pushChunk(lines.length);
  }

  if (chunks.length === 0) {
    chunks.push({
      title,
      text: normalizeNewlines(content).trim(),
      startLine: 1,
      endLine: lines.length,
    });
  }

  return chunks;
}

function extractApiTokens(text) {
  const tokens = new Set();
  const apiMatches = String(text || "").match(/\b(?:Pro|PRO)[A-Za-z0-9_]+\b/g) || [];
  for (const token of apiMatches) {
    tokens.add(token.toLowerCase());
  }
  return Array.from(tokens).sort();
}

function tokenizeQuery(query) {
  const normalized = String(query || "").trim().toLowerCase();
  const tokens = normalized.match(/[a-z0-9_]+/g) || [];
  return { normalized, tokens };
}

function countOccurrences(text, needle) {
  if (!needle) return 0;
  const haystack = String(text || "").toLowerCase();
  const target = String(needle || "").toLowerCase();
  let count = 0;
  let offset = 0;
  while (offset >= 0) {
    offset = haystack.indexOf(target, offset);
    if (offset < 0) break;
    count += 1;
    offset += target.length || 1;
  }
  return count;
}

function detectQueryThemes(query) {
  const normalized = String(query || "").toLowerCase();
  return {
    sketch: /草绘|sketch|sketched|skt|extrude|拉伸|first feature|protrusion/i.test(normalized),
    hole: /孔|hole|drill|钻孔/i.test(normalized),
    datum: /基准|datum|plane|axis|csys|坐标/i.test(normalized),
  };
}

function applyThemeBoost(entry, score, themes) {
  const haystack = `${entry.title || ""}\n${entry.sourcePath || ""}\n${entry.text || ""}`.toLowerCase();

  if (themes.sketch) {
    if (/skt|sketch|extrude|first feature|featurecreate|featcreat/i.test(haystack)) {
      score += 45;
    }
    if (/profeaturewithoptionscreate|prosection2dalloc|proelementspecialvalueset|profeaturewithoptionsredefine/i.test(haystack)) {
      score += 35;
    }
  }

  if (themes.hole && /hole|drill/i.test(haystack)) {
    score += 40;
  }

  if (themes.datum && /datum|axis|plane|csys/i.test(haystack)) {
    score += 25;
  }

  return score;
}

function isPreferredOfficialSource(sourcePath) {
  const normalized = String(sourcePath || "").toLowerCase();
  return (
    normalized.includes("d:\\ptc\\creo10m050\\creo 10.0.5.0\\common files\\protoolkit") ||
    normalized.includes("media_extract\\official_") ||
    normalized.includes("media_extract\\protoolkit\\protkdoc")
  );
}

function makeSnippet(text, terms) {
  const source = String(text || "");
  const lower = source.toLowerCase();
  let position = -1;
  let matched = "";
  for (const term of terms) {
    const termLower = term.toLowerCase();
    const next = lower.indexOf(termLower);
    if (next >= 0 && (position < 0 || next < position)) {
      position = next;
      matched = term;
    }
  }
  if (position < 0) {
    position = 0;
  }
  const start = Math.max(0, position - 120);
  const end = Math.min(source.length, position + 260);
  let snippet = source.slice(start, end).replace(/\s+/g, " ").trim();
  if (start > 0) snippet = `... ${snippet}`;
  if (end < source.length) snippet = `${snippet} ...`;
  return { snippet, matched };
}

function loadJson(filePath, fallback) {
  if (!exists(filePath)) return fallback;
  try {
    return JSON.parse(fs.readFileSync(filePath, "utf8"));
  } catch {
    return fallback;
  }
}

function writeJson(filePath, value) {
  fs.writeFileSync(filePath, `${JSON.stringify(value, null, 2)}\n`, "utf8");
}

function parseArgs(argv) {
  const out = { _: [] };
  for (let index = 0; index < argv.length; index += 1) {
    const current = argv[index];
    if (current.startsWith("--")) {
      const key = current.replace(/^--/, "");
      const next = argv[index + 1];
      if (next && !next.startsWith("--")) {
        out[key] = next;
        index += 1;
      } else {
        out[key] = true;
      }
    } else {
      out._.push(current);
    }
  }
  return out;
}

function buildKnowledgeBase(options = {}) {
  const sourceRoots = options.sources || DEFAULT_SOURCE_ROOTS;
  const timestamp = new Date().toISOString();
  const manifestPath = path.join(DIRS.raw, "manifest.json");
  const parsedManifestPath = path.join(DIRS.parsed, "manifest.json");
  const chunksPath = path.join(DIRS.index, "chunks.jsonl");
  const indexMetaPath = path.join(DIRS.index, "index.json");
  const apiIndexPath = path.join(DIRS.index, "api_index.json");

  ensureDir(DIRS.raw);
  ensureDir(DIRS.parsed);
  ensureDir(DIRS.index);
  ensureDir(DIRS.playbooks);
  ensureDir(DIRS.cases);

  const previousManifest = loadJson(manifestPath, { files: [] });
  const previousBySource = new Map(
    (previousManifest.files || []).map((entry) => [entry.sourcePath, entry])
  );

  const sourceFiles = collectSourceFiles(sourceRoots);
  const rawManifest = [];
  const parsedManifest = [];
  const chunks = [];
  const apiIndex = {};
  let changedFiles = 0;
  let totalBytes = 0;

  for (const file of sourceFiles) {
    const stat = fs.statSync(file.sourcePath);
    totalBytes += stat.size;
    const previous = previousBySource.get(file.sourcePath);
    const relative = relFromRoot(file.sourceRoot, file.sourcePath);
    const rawTarget = targetPathFor(DIRS.raw, file.sourceLabel, file.sourceRoot, file.sourcePath);
    const parsedTarget = targetPathFor(DIRS.parsed, file.sourceLabel, file.sourceRoot, file.sourcePath, ".json");
    const currentStamp = `${stat.size}:${stat.mtimeMs}`;
    const unchanged = previous && previous.stamp === currentStamp && exists(previous.rawPath) && exists(previous.parsedPath);
    let parsedRecord = null;
    let kind = inferKind(file.sourcePath);

    ensureDir(path.dirname(rawTarget));
    ensureDir(path.dirname(parsedTarget));

    if (!unchanged) {
      fs.copyFileSync(file.sourcePath, rawTarget);
      let text = readTextFile(file.sourcePath);
      let htmlTitle = "";
      if (path.extname(file.sourcePath).toLowerCase() === ".html" || path.extname(file.sourcePath).toLowerCase() === ".htm") {
        const stripped = stripHtml(text);
        text = stripped.text;
        htmlTitle = stripped.title;
      }
      const docTitle = inferTitle(file.sourcePath, text, htmlTitle);
      const contentHash = sha1(text);
      const sourceChunks = splitIntoChunks(text, file.sourcePath, docTitle, kind);
      parsedRecord = {
        sourceLabel: file.sourceLabel,
        sourceRoot: file.sourceRoot,
        sourcePath: file.sourcePath,
        relativePath: relative,
        rawPath: rawTarget,
        parsedAt: timestamp,
        kind,
        title: docTitle,
        hash: contentHash,
        size: stat.size,
        mtimeMs: stat.mtimeMs,
        chunkCount: sourceChunks.length,
        chunks: sourceChunks.map((chunk, chunkIndex) => ({
          chunkIndex,
          title: chunk.title,
          startLine: chunk.startLine,
          endLine: chunk.endLine,
          text: chunk.text,
          apiTokens: extractApiTokens(chunk.text),
        })),
      };
      writeJson(parsedTarget, parsedRecord);
      changedFiles += 1;
    } else {
      parsedRecord = loadJson(parsedTarget, null);
      if (!parsedRecord) {
        fs.copyFileSync(file.sourcePath, rawTarget);
        let text = readTextFile(file.sourcePath);
        let htmlTitle = "";
        if (path.extname(file.sourcePath).toLowerCase() === ".html" || path.extname(file.sourcePath).toLowerCase() === ".htm") {
          const stripped = stripHtml(text);
          text = stripped.text;
          htmlTitle = stripped.title;
        }
        const docTitle = inferTitle(file.sourcePath, text, htmlTitle);
        const contentHash = sha1(text);
        const sourceChunks = splitIntoChunks(text, file.sourcePath, docTitle, kind);
        parsedRecord = {
          sourceLabel: file.sourceLabel,
          sourceRoot: file.sourceRoot,
          sourcePath: file.sourcePath,
          relativePath: relative,
          rawPath: rawTarget,
          parsedAt: previous ? previous.parsedAt : timestamp,
          kind,
          title: docTitle,
          hash: contentHash,
          size: stat.size,
          mtimeMs: stat.mtimeMs,
          chunkCount: sourceChunks.length,
          chunks: sourceChunks.map((chunk, chunkIndex) => ({
            chunkIndex,
            title: chunk.title,
            startLine: chunk.startLine,
            endLine: chunk.endLine,
            text: chunk.text,
            apiTokens: extractApiTokens(chunk.text),
          })),
        };
        writeJson(parsedTarget, parsedRecord);
      }
    }
    rawManifest.push({
      sourceLabel: file.sourceLabel,
      sourceRoot: file.sourceRoot,
      sourcePath: file.sourcePath,
      relativePath: relative,
      rawPath: rawTarget,
      parsedPath: parsedTarget,
      stamp: currentStamp,
      size: stat.size,
      mtimeMs: stat.mtimeMs,
      hash: parsedRecord ? parsedRecord.hash : null,
      kind,
      title: parsedRecord ? parsedRecord.title : path.basename(file.sourcePath),
    });
    parsedManifest.push({
      sourcePath: file.sourcePath,
      parsedPath: parsedTarget,
      chunkCount: parsedRecord ? parsedRecord.chunkCount : 0,
    });

    const chunksForFile = parsedRecord ? parsedRecord.chunks || [] : [];
    for (const chunk of chunksForFile) {
      const globalId = `${file.sourceLabel}:${relative}:${chunk.chunkIndex}`;
      const record = {
        id: globalId,
        sourceLabel: file.sourceLabel,
        sourcePath: file.sourcePath,
        relativePath: relative,
        rawPath: rawTarget,
        parsedPath: parsedTarget,
        title: parsedRecord ? parsedRecord.title : path.basename(file.sourcePath),
        chunkTitle: chunk.title,
        chunkIndex: chunk.chunkIndex,
        startLine: chunk.startLine,
        endLine: chunk.endLine,
        kind,
        text: chunk.text,
        apiTokens: chunk.apiTokens || [],
      };
      chunks.push(record);
      for (const token of record.apiTokens) {
        if (!apiIndex[token]) {
          apiIndex[token] = [];
        }
        apiIndex[token].push(record.id);
      }
    }
  }

  writeJson(manifestPath, {
    generatedAt: timestamp,
    sourceRoots,
    fileCount: rawManifest.length,
    changedFiles,
    totalBytes,
    files: rawManifest,
  });

  writeJson(parsedManifestPath, {
    generatedAt: timestamp,
    fileCount: parsedManifest.length,
    files: parsedManifest,
  });

  fs.writeFileSync(chunksPath, chunks.map((entry) => JSON.stringify(entry)).join("\n") + (chunks.length ? "\n" : ""), "utf8");
  writeJson(indexMetaPath, {
    generatedAt: timestamp,
    fileCount: rawManifest.length,
    chunkCount: chunks.length,
    sourceRoots,
    chunksFile: chunksPath,
    apiIndexFile: apiIndexPath,
  });
  writeJson(apiIndexPath, apiIndex);

  return {
    generatedAt: timestamp,
    fileCount: rawManifest.length,
    changedFiles,
    chunkCount: chunks.length,
    totalBytes,
    sourceRoots,
  };
}

function loadChunks() {
  const chunksPath = path.join(DIRS.index, "chunks.jsonl");
  if (!exists(chunksPath)) {
    return [];
  }
  const lines = fs.readFileSync(chunksPath, "utf8").split(/\r?\n/).filter(Boolean);
  return lines.map((line) => JSON.parse(line));
}

function searchKnowledgeBase(query, options = {}) {
  const { normalized, tokens } = tokenizeQuery(query);
  const chunks = loadChunks();
  const apiIndexPath = path.join(DIRS.index, "api_index.json");
  const apiIndex = loadJson(apiIndexPath, {});
  const exactPhrase = normalized;
  const themes = detectQueryThemes(query);
  const candidateIds = new Set();

  for (const token of tokens) {
    const postings = apiIndex[token];
    if (Array.isArray(postings)) {
      for (const id of postings) {
        candidateIds.add(id);
      }
    }
  }

  const candidates = candidateIds.size > 0
    ? chunks.filter((entry) => candidateIds.has(entry.id))
    : chunks;

  const scored = candidates.map((entry) => {
    const haystack = String(entry.text || "").toLowerCase();
    const title = String(entry.title || "").toLowerCase();
    const chunkTitle = String(entry.chunkTitle || "").toLowerCase();
    const sourcePath = String(entry.sourcePath || "").toLowerCase();
    let score = 0;

    if (exactPhrase && haystack.includes(exactPhrase)) score += 100;
    if (exactPhrase && title.includes(exactPhrase)) score += 70;
    if (exactPhrase && chunkTitle.includes(exactPhrase)) score += 50;
    if (exactPhrase && sourcePath.includes(exactPhrase)) score += 30;

    for (const token of tokens) {
      const tokenLower = token.toLowerCase();
      if (title.includes(tokenLower)) score += 20;
      if (chunkTitle.includes(tokenLower)) score += 15;
      if (sourcePath.includes(tokenLower)) score += 8;
      score += Math.min(40, countOccurrences(haystack, tokenLower) * 6);
    }

    if (/pro[a-z0-9_]+/i.test(query) && entry.apiTokens && entry.apiTokens.length > 0) {
      const tokenMatches = entry.apiTokens.filter((token) => query.toLowerCase().includes(token.toLowerCase()));
      score += tokenMatches.length * 25;
    }

    score = applyThemeBoost(entry, score, themes);

    return { entry, score };
  });

  scored.sort((left, right) => right.score - left.score);
  const limit = Math.max(1, Number(options.limit || 10));
  const results = scored.slice(0, limit).filter((item) => item.score > 0 || tokens.length === 0);

  return results.map(({ entry, score }) => {
    const { snippet, matched } = makeSnippet(entry.text, tokens.length > 0 ? tokens : [exactPhrase]);
    return {
      score,
      id: entry.id,
      title: entry.title,
      chunkTitle: entry.chunkTitle,
      sourcePath: entry.sourcePath,
      relativePath: entry.relativePath,
      rawPath: entry.rawPath,
      parsedPath: entry.parsedPath,
      startLine: entry.startLine,
      endLine: entry.endLine,
      kind: entry.kind,
      matched,
      snippet,
    };
  });
}

function loadLocalTextEntries(rootDir, category) {
  const entries = [];
  if (!exists(rootDir)) {
    return entries;
  }

  walkFiles(rootDir, (filePath) => {
    const ext = path.extname(filePath).toLowerCase();
    if (![".md", ".markdown", ".txt", ".html", ".htm"].includes(ext)) {
      return;
    }

    const raw = readTextFile(filePath);
    const parsed = ext === ".html" || ext === ".htm" ? stripHtml(raw).text : raw;
    const base = path.basename(filePath);
    entries.push({
      id: `${category}:${path.relative(rootDir, filePath)}`,
      category,
      sourcePath: filePath,
      title: inferTitle(filePath, parsed, ext === ".html" || ext === ".htm" ? stripHtml(raw).title : ""),
      text: parsed,
      apiTokens: extractApiTokens(parsed),
      kind: category,
      relativePath: path.relative(rootDir, filePath),
      chunkTitle: base,
      startLine: 1,
      endLine: parsed.split(/\n/).length,
    });
  });

  return entries;
}

function scoreTextEntries(entries, query) {
  const { normalized, tokens } = tokenizeQuery(query);
  const themes = detectQueryThemes(query);
  return entries
    .map((entry) => {
      const haystack = String(entry.text || "").toLowerCase();
      const title = String(entry.title || "").toLowerCase();
      const sourcePath = String(entry.sourcePath || "").toLowerCase();
      const chunkTitle = String(entry.chunkTitle || "").toLowerCase();
      let score = 0;

      if (normalized && haystack.includes(normalized)) score += 90;
      if (normalized && title.includes(normalized)) score += 70;
      if (normalized && sourcePath.includes(normalized)) score += 20;

      for (const token of tokens) {
        const tokenLower = token.toLowerCase();
        if (title.includes(tokenLower)) score += 18;
        if (sourcePath.includes(tokenLower)) score += 10;
        if (chunkTitle.includes(tokenLower)) score += 12;
        score += Math.min(30, countOccurrences(haystack, tokenLower) * 5);
      }

      score = applyThemeBoost(entry, score, themes);

      return { entry, score };
    })
    .sort((left, right) => right.score - left.score);
}

function summariseTokensFromResults(results, maxCount = 8) {
  const seen = new Set();
  const output = [];
  for (const result of results) {
    for (const token of result.apiTokens || []) {
      if (seen.has(token)) {
        continue;
      }
      seen.add(token);
      output.push(token);
      if (output.length >= maxCount) {
        return output;
      }
    }
  }
  return output;
}

function recommendCallChain(query, officialResults, playbookResults) {
  const normalized = String(query || "").toLowerCase();
  const chain = [];

  const add = (token) => {
    if (!token || chain.includes(token)) {
      return;
    }
    chain.push(token);
  };

  if (/草绘|sketch|sketched curve|first feature|拉伸|extrude|protrusion/i.test(normalized)) {
    add("ProFeatureWithoptionsCreate");
    add("ProFeatureElemtreeExtract");
    add("ProSection2DAlloc");
    add("ProSectionEntityAdd");
    add("ProSectionEpsilonSet");
    add("ProSectionAutodim");
    add("ProSectionRegenerate");
    add("ProElementSpecialvalueSet");
    add("ProFeatureWithoptionsRedefine");
  } else if (/孔|hole|钻孔/i.test(normalized)) {
    add("ProHoleCreate");
    add("ProFeatureWithoptionsCreate");
    add("ProFeatureWithoptionsRedefine");
  }

  for (const token of summariseTokensFromResults(officialResults, 12)) {
    add(token);
  }

  if (chain.length === 0) {
    for (const token of summariseTokensFromResults(playbookResults, 6)) {
      add(token);
    }
  }

  return chain;
}

function buildAutoAdvisor(query, options = {}) {
  const limit = Math.max(1, Number(options.limit || 5));
  const officialCandidates = searchKnowledgeBase(query, { limit: Math.max(10, limit * 4) });
  const preferredOfficial = officialCandidates.filter((result) => isPreferredOfficialSource(result.sourcePath));
  const officialResults = (preferredOfficial.length > 0 ? preferredOfficial : officialCandidates).slice(0, limit);
  const playbookResults = scoreTextEntries(loadLocalTextEntries(DIRS.playbooks, "playbook"), query)
    .filter((item) => item.score > 0)
    .slice(0, limit)
    .map(({ entry, score }) => ({ ...entry, score }));
  const caseResults = scoreTextEntries(loadLocalTextEntries(DIRS.cases, "case"), query)
    .filter((item) => item.score > 0)
    .slice(0, limit)
    .map(({ entry, score }) => ({ ...entry, score }));
  const callChain = recommendCallChain(query, officialResults, playbookResults);
  const primaryOfficial = officialResults[0] || null;
  const primaryPlaybook = playbookResults[0] || null;
  const primaryCase = caseResults[0] || null;

  return {
    query,
    officialResults,
    playbookResults,
    caseResults,
    callChain,
    recommendations: [
      primaryOfficial
        ? `Open official source: ${primaryOfficial.sourcePath}`
        : "No strong official source found. Broaden the query to include an API name or sample name.",
      primaryPlaybook
        ? `Compare against validated playbook: ${primaryPlaybook.sourcePath}`
        : "No matching playbook yet. Add a successful run to playbooks when one is validated.",
      primaryCase
        ? `Review recent case: ${primaryCase.sourcePath}`
        : "No matching case yet. Save the latest debug session as a case to improve reuse.",
    ],
  };
}

function formatAutoAdvisor(advisor) {
  const lines = [];
  lines.push(`Query: ${advisor.query}`);
  lines.push("");
  lines.push("Official sources:");
  if (advisor.officialResults.length === 0) {
    lines.push("  - none");
  } else {
    advisor.officialResults.slice(0, 5).forEach((result, index) => {
      lines.push(`  ${index + 1}. ${result.title}`);
      lines.push(`     Source: ${result.sourcePath}`);
      lines.push(`     Snippet: ${result.snippet}`);
    });
  }

  lines.push("");
  lines.push("Validated playbooks:");
  if (advisor.playbookResults.length === 0) {
    lines.push("  - none");
  } else {
    advisor.playbookResults.forEach((entry, index) => {
      lines.push(`  ${index + 1}. ${entry.title}`);
      lines.push(`     Source: ${entry.sourcePath}`);
      lines.push(`     Snippet: ${makeSnippet(entry.text, tokenizeQuery(advisor.query).tokens.length > 0 ? tokenizeQuery(advisor.query).tokens : [advisor.query]).snippet}`);
    });
  }

  lines.push("");
  lines.push("Relevant cases:");
  if (advisor.caseResults.length === 0) {
    lines.push("  - none");
  } else {
    advisor.caseResults.forEach((entry, index) => {
      lines.push(`  ${index + 1}. ${entry.title}`);
      lines.push(`     Source: ${entry.sourcePath}`);
      lines.push(`     Snippet: ${makeSnippet(entry.text, tokenizeQuery(advisor.query).tokens.length > 0 ? tokenizeQuery(advisor.query).tokens : [advisor.query]).snippet}`);
    });
  }

  lines.push("");
  lines.push("Recommended call chain:");
  if (advisor.callChain.length === 0) {
    lines.push("  - no clear chain inferred yet");
  } else {
    advisor.callChain.forEach((token, index) => {
      lines.push(`  ${index + 1}. ${token}`);
    });
  }

  lines.push("");
  lines.push("Recommended next steps:");
  advisor.recommendations.forEach((line) => {
    lines.push(`  - ${line}`);
  });

  return lines.join("\n").trimEnd() + "\n";
}

function formatSearchResults(query, results) {
  const lines = [];
  lines.push(`Query: ${query}`);
  lines.push(`Results: ${results.length}`);
  lines.push("");
  results.forEach((result, index) => {
    lines.push(`${index + 1}. [${result.score}] ${result.title}`);
    lines.push(`   Source: ${result.sourcePath}`);
    lines.push(`   Chunk: ${result.chunkTitle} (${result.startLine}-${result.endLine})`);
    lines.push(`   Snippet: ${result.snippet}`);
    lines.push("");
  });
  return lines.join("\n").trimEnd() + "\n";
}

function saveCase(options = {}) {
  const timestamp = new Date();
  const isoDate = timestamp.toISOString().slice(0, 10);
  const stamp = timestamp.toISOString().replace(/[:.]/g, "-");
  const name = safeName(options.name || "case", "case");
  const fileName = `${isoDate}_${name}_${stamp}.md`;
  const target = path.join(DIRS.cases, fileName);
  const debugPath = options.debug || "D:\\PTC\\CodexToolkitBridge\\queue\\last_run_debug.txt";
  const debugContent = exists(debugPath) ? fs.readFileSync(debugPath, "utf8") : "";
  const body = [
    `# Case: ${options.title || name}`,
    "",
    `- Date: ${timestamp.toISOString()}`,
    `- Goal: ${options.goal || ""}`,
    `- Source: ${options.source || ""}`,
    `- Outcome: ${options.outcome || ""}`,
    "",
    "## Debug Log",
    "",
    "```text",
    debugContent.trimEnd(),
    "```",
    "",
    "## Notes",
    "",
    options.notes || "",
    "",
  ].join("\n");

  fs.writeFileSync(target, body, "utf8");
  return target;
}

function printHelp() {
  console.log([
    "Creo TOOLKIT local knowledge base",
    "",
    "Usage:",
    "  node knowledge_base/kb.js build",
    "  node knowledge_base/kb.js search <query>",
    "  node knowledge_base/kb.js auto <query>",
    "  node knowledge_base/kb.js case --name <name> --goal <goal> --outcome <outcome>",
    "",
    "Options:",
    "  --limit <n>   Limit search results",
    "  --debug <p>   Debug log path for case capture",
    "  --title <t>   Case title",
    "  --source <s>  Case source note",
    "  --notes <n>   Additional notes",
  ].join("\n"));
}

function main() {
  const args = parseArgs(process.argv.slice(2));
  const command = (args._[0] || "build").toLowerCase();

  if (command === "build") {
    const result = buildKnowledgeBase();
    console.log(`Built knowledge base: ${JSON.stringify(result, null, 2)}`);
    return;
  }

  if (command === "search") {
    const query = args._.slice(1).join(" ");
    if (!query) {
      printHelp();
      process.exitCode = 1;
      return;
    }
    const results = searchKnowledgeBase(query, { limit: args.limit });
    process.stdout.write(formatSearchResults(query, results));
    return;
  }

  if (command === "auto") {
    const query = args._.slice(1).join(" ");
    if (!query) {
      printHelp();
      process.exitCode = 1;
      return;
    }
    const advisor = buildAutoAdvisor(query, { limit: args.limit });
    process.stdout.write(formatAutoAdvisor(advisor));
    return;
  }

  if (command === "case") {
    const target = saveCase({
      name: args.name,
      title: args.title,
      goal: args.goal,
      source: args.source,
      notes: args.notes,
      outcome: args.outcome,
      debug: args.debug,
    });
    console.log(`Saved case: ${target}`);
    return;
  }

  printHelp();
}

if (require.main === module) {
  main();
}

module.exports = {
  buildKnowledgeBase,
  searchKnowledgeBase,
  buildAutoAdvisor,
  saveCase,
  formatAutoAdvisor,
  formatSearchResults,
  recommendCallChain,
};
