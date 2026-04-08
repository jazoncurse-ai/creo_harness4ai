#!/usr/bin/env node

const fs = require("fs");
const path = require("path");

const cwd = process.cwd();
const CREO_BASE = "D:\\PTC\\Creo10M050\\Creo 10.0.5.0";
const COMMON = path.join(CREO_BASE, "Common Files");
const TOOLKIT_ROOT = path.join(cwd, "toolkit_app");
const KNOWN_SOURCE_MEDIA = "C:\\Users\\诸卓成\\Downloads\\Creo10-100WIN-CD-470_10-0-5-0_Win64";

function exists(target) {
  try {
    return fs.existsSync(target);
  } catch {
    return false;
  }
}

function readIfExists(target) {
  return exists(target) ? fs.readFileSync(target, "utf8") : null;
}

function findInPath(name) {
  const entries = (process.env.PATH || "").split(path.delimiter).filter(Boolean);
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

function parseRegistrationFile(registrationPath) {
  const content = readIfExists(registrationPath);
  if (!content) return null;

  const out = { path: registrationPath };
  content.split(/\r?\n/).forEach((line) => {
    const trimmed = line.trim();
    if (!trimmed) return;
    const firstSpace = trimmed.indexOf(" ");
    const key = (firstSpace === -1 ? trimmed : trimmed.slice(0, firstSpace)).toUpperCase();
    const value = firstSpace === -1 ? "" : trimmed.slice(firstSpace + 1).trim();
    if (key === "NAME") out.name = value;
    if (key === "EXEC_FILE") out.execFile = value;
    if (key === "TEXT_DIR") out.textDir = value;
  });
  out.execFileExists = Boolean(out.execFile && exists(out.execFile));
  out.textDirExists = Boolean(out.textDir && exists(out.textDir));
  return out;
}

function locateDeveloperCommandPromptHints() {
  const candidates = [
    "C:\\BuildTools2019",
    "C:\\Program Files\\Microsoft Visual Studio",
    "C:\\Program Files (x86)\\Microsoft Visual Studio",
  ];
  const hits = [];

  for (const base of candidates) {
    if (!exists(base)) continue;
    try {
      const years = fs.readdirSync(base);
      for (const year of years) {
        const vcvars = path.join(base, year, "BuildTools", "VC", "Auxiliary", "Build", "vcvars64.bat");
        const community = path.join(base, year, "Community", "VC", "Auxiliary", "Build", "vcvars64.bat");
        const direct = path.join(base, "VC", "Auxiliary", "Build", "vcvars64.bat");
        if (exists(vcvars)) hits.push(vcvars);
        if (exists(community)) hits.push(community);
        if (exists(direct)) hits.push(direct);
      }
    } catch {
      // ignore
    }
  }

  return hits;
}

function assess() {
  const toolkitIncludeDir = path.join(COMMON, "protoolkit", "includes");
  const toolkitObjDir = path.join(COMMON, "x86e_win64", "obj");
  const installerXml = path.join(CREO_BASE, "Parametric", "bin", "pim", "xml", "pma.p.xml");
  const installerXmlContent = readIfExists(installerXml);
  const sourceMediaMatch = installerXmlContent && installerXmlContent.match(/<PROPERTY name="\[SOURCE\]">([^<]+)<\/PROPERTY>/);
  const xmlSourceMediaPath = sourceMediaMatch ? sourceMediaMatch[1] : null;
  const fallbackSourceMediaPath = KNOWN_SOURCE_MEDIA;
  const sourceMediaPath = xmlSourceMediaPath && exists(xmlSourceMediaPath)
    ? xmlSourceMediaPath
    : fallbackSourceMediaPath;
  const ptcStatusBat = path.join(CREO_BASE, "Parametric", "bin", "ptcstatus.bat");
  const ptcStatusContent = readIfExists(ptcStatusBat);
  const defaultLicenseMatch = ptcStatusContent && ptcStatusContent.match(/set PTC_D_LICENSE_FILE=([^\r\n]+)/i);
  const defaultLicenseValue = defaultLicenseMatch ? defaultLicenseMatch[1].trim() : null;
  const workspaceRegistration = parseRegistrationFile(path.join(TOOLKIT_ROOT, "protk.dat"));
  const systemRegistration = parseRegistrationFile("D:\\PTC\\Protk.dat");
  const clPath = findInPath("cl");
  const vcvarsHints = locateDeveloperCommandPromptHints();
  const discoveredCl =
    clPath ||
    [
      "C:\\BuildTools2019\\VC\\Tools\\MSVC\\14.24.28314\\bin\\Hostx64\\x64\\cl.exe",
    ].find((candidate) => exists(candidate)) ||
    null;
  const problems = [];
  const nextActions = [];

  if (!exists(CREO_BASE)) problems.push("Creo loadpoint not found.");
  if (!exists(toolkitIncludeDir)) problems.push("Creo TOOLKIT headers are missing.");
  if (!discoveredCl) problems.push("MSVC compiler not found in current PATH.");
  if (!workspaceRegistration) problems.push("Workspace protk.dat has not been generated yet.");
  if (workspaceRegistration && !workspaceRegistration.execFileExists) problems.push("Workspace Toolkit DLL has not been built yet.");
  if (workspaceRegistration && !workspaceRegistration.textDirExists) problems.push("Workspace text directory is missing.");
  if (!process.env.PTC_D_LICENSE_FILE && !process.env.LM_LICENSE_FILE) {
    problems.push("No license environment variable is visible in this shell.");
  }
  if (defaultLicenseValue && defaultLicenseValue.includes(";")) {
    const firstLicenseEntry = defaultLicenseValue.split(";")[0];
    if (firstLicenseEntry.includes("\\") && !exists(firstLicenseEntry)) {
      problems.push(`Default PTC license path from ptcstatus.bat does not exist: ${firstLicenseEntry}`);
    }
  }
  if (sourceMediaPath && !exists(sourceMediaPath)) {
    problems.push(`Creo source media is missing: ${sourceMediaPath}`);
  }

  if (!exists(toolkitIncludeDir)) {
    nextActions.push("Re-run Creo installer and add the optional component 'API Toolkits'.");
  }
  if (!clPath) {
    nextActions.push("Install Visual Studio Build Tools with MSVC, or run this workspace from a Developer Command Prompt.");
  }
  if (workspaceRegistration && !workspaceRegistration.execFileExists) {
    nextActions.push("Build toolkit_app/src/codex_toolkit_bridge.c into toolkit_app/x86e_win64/codex_toolkit_bridge.dll.");
  }
  if (workspaceRegistration) {
    nextActions.push("Load toolkit_app/protk.dat from Creo Auxiliary Applications or reference it from config.pro.");
  }
  if (sourceMediaPath && !exists(sourceMediaPath)) {
    nextActions.push("Restore the original Creo installation media so reconfigure can add API Toolkits.");
  }

  return {
    checkedAt: new Date().toISOString(),
    creo: {
      baseDir: CREO_BASE,
      exists: exists(CREO_BASE),
      toolkitIncludeDir,
      toolkitIncludeDirExists: exists(toolkitIncludeDir),
      toolkitObjDir,
      toolkitObjDirExists: exists(toolkitObjDir),
      creoJsExists: exists(path.join(COMMON, "apps", "creojs", "creojsweb", "creojs.js")),
      protkUnlockExists: exists(path.join(toolkitObjDir, "protk_unlock.exe")),
      lmutilExists: exists(path.join(toolkitObjDir, "lmutil.exe")),
      installerXml,
      sourceMediaPath,
      sourceMediaExists: sourceMediaPath ? exists(sourceMediaPath) : false,
      xmlSourceMediaPath,
    },
    build: {
      clPath: discoveredCl,
      vcvarsHints,
    },
    license: {
      PTC_D_LICENSE_FILE: process.env.PTC_D_LICENSE_FILE || null,
      LM_LICENSE_FILE: process.env.LM_LICENSE_FILE || null,
      defaultFromPtcstatusBat: defaultLicenseValue,
    },
    registrations: {
      workspace: workspaceRegistration,
      system: systemRegistration,
    },
    problems,
    nextActions,
  };
}

function main() {
  const report = assess();
  const reportPath = path.join(TOOLKIT_ROOT, "doctor-report.json");
  fs.mkdirSync(TOOLKIT_ROOT, { recursive: true });
  fs.writeFileSync(reportPath, JSON.stringify(report, null, 2), "utf8");

  console.log("Creo Toolkit doctor");
  console.log("=".repeat(22));
  console.log(JSON.stringify(report, null, 2));
  console.log("");
  console.log(`Saved report: ${reportPath}`);
}

main();
