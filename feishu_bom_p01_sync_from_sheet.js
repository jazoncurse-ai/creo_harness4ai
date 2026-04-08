import fs from "node:fs";
import https from "node:https";
import path from "node:path";
import Lark from "file:///C:/openclaw/nvm/v22.22.0/node_modules/@mi/feishu/node_modules/@larksuiteoapi/node-sdk/lib/index.js";

const BOM_APP = "QuMhbaXvxaEyKlsqpxCcejwenRd";
const BOM_TABLE = "tblFlP9yjx9U3rNH";
const BOM_VIEW = "vewXA8r24R";

const SHEET_TOKEN = "V6cgsgCanhVJc4tCdxwcc1VDnBg";
const SHEET_ID = "OzRkS6";
const SHEET_RANGE = `${SHEET_ID}!A1:Z1000`;

const OUTPUT_DIR = path.resolve("feishu_match_output", "bom_p01_sync");
const AUTH_URL = new URL("file:///C:/Users/%E8%AF%B8%E5%8D%93%E6%88%90/.feishu/auth.json");

const BOM_TARGET_FIELDS = [
  "供应商",
  "招标选型图纸",
  "选型完成时间",
  "计划锁图时间",
  "P01需求到料时间",
  "P01组装上线",
  "到料地址",
  "量产标准物料周期",
];

const SOURCE_TO_TARGET = {
  供应商: "供应商",
  招标选型图纸: "招标选型图纸",
  选型完成时间: "选型完成时间",
  计划锁图时间: "计划锁图时间",
  "P01需求到料时间（ETA）": "P01需求到料时间",
  P01组装上线: "P01组装上线",
  "到料地址(自己check）)": "到料地址",
  "量产标准物料周期（自己check）": "量产标准物料周期",
};

function ensureDir(dir) {
  fs.mkdirSync(dir, { recursive: true });
}

function normalizeKey(value) {
  return String(value || "")
    .trim()
    .replace(/[\s\u3000_\-./()（）]/g, "")
    .toUpperCase();
}

function readAuth() {
  return JSON.parse(fs.readFileSync(AUTH_URL, "utf8"));
}

function writeAuth(auth) {
  fs.writeFileSync(AUTH_URL, JSON.stringify(auth, null, 2));
}

async function getClientAndToken() {
  const auth = readAuth();
  const client = new Lark.Client({
    appId: "cli_a87df0ed62b11013",
    appSecret: "GYktVEs6nbvlvCfsrhjYqgvQ8nVJsZ5i",
    appType: Lark.AppType.SelfBuild,
    domain: Lark.Domain.Feishu,
  });

  let token = auth.access_token;
  const now = Date.now() / 1000;
  if (!token || auth.expires_at <= now) {
    const refresh = await client.authen.oidcRefreshAccessToken.create({
      data: { grant_type: "refresh_token", refresh_token: auth.refresh_token },
    });
    if (!refresh.data?.access_token) {
      throw new Error("Token refresh failed. Please run feishu auth login.");
    }
    auth.access_token = refresh.data.access_token;
    auth.refresh_token = refresh.data.refresh_token || auth.refresh_token;
    auth.expires_at = now + (refresh.data.expires_in || 7200);
    auth.refresh_expires_at = now + (refresh.data.refresh_expires_in || 2592000);
    writeAuth(auth);
    token = auth.access_token;
  }

  return { client, token, withUAT: Lark.withUserAccessToken(token) };
}

function fetchSheetRange(token) {
  return new Promise((resolve, reject) => {
    const req = https.request(
      {
        hostname: "open.feishu.cn",
        path: `/open-apis/sheets/v2/spreadsheets/${SHEET_TOKEN}/values/${encodeURIComponent(SHEET_RANGE)}`,
        method: "GET",
        headers: {
          Authorization: `Bearer ${token}`,
        },
      },
      (res) => {
        let data = "";
        res.on("data", (chunk) => {
          data += chunk;
        });
        res.on("end", () => {
          try {
            const payload = JSON.parse(data);
            if (payload.code !== 0) {
              reject(new Error(`Sheet fetch failed: ${data}`));
              return;
            }
            resolve(payload.data.valueRange.values || []);
          } catch (error) {
            reject(error);
          }
        });
      },
    );
    req.on("error", reject);
    req.end();
  });
}

function richCellToText(cell) {
  if (cell === null || cell === undefined) return "";
  if (typeof cell === "string" || typeof cell === "number" || typeof cell === "boolean") return String(cell);
  if (Array.isArray(cell)) {
    return cell.map((part) => richCellToText(part)).join("");
  }
  if (typeof cell === "object") {
    if (typeof cell.text === "string") return cell.text;
    if (typeof cell.name === "string") return cell.name;
  }
  return String(cell);
}

function excelSerialToMs(value) {
  if (value === null || value === undefined || value === "") return null;
  const numeric = Number(value);
  if (!Number.isFinite(numeric)) return null;
  const excelEpoch = Date.UTC(1899, 11, 30);
  return Math.round(excelEpoch + numeric * 86400000);
}

function deepEqual(a, b) {
  return JSON.stringify(a) === JSON.stringify(b);
}

function hasAnyValue(payload) {
  return Object.values(payload).some((value) => {
    if (Array.isArray(value)) return value.length > 0;
    return value !== null && value !== undefined && value !== "";
  });
}

function buildSourceMap(rows) {
  const headers = (rows[1] || []).map((cell) => richCellToText(cell).trim());
  const map = new Map();
  for (const row of rows.slice(2)) {
    const values = {};
    for (let idx = 0; idx < headers.length; idx += 1) {
      values[headers[idx]] = row[idx];
    }
    const materialName = richCellToText(values["物料名称"]).trim();
    if (!materialName) continue;

    const payload = {};
    for (const [sourceName, targetName] of Object.entries(SOURCE_TO_TARGET)) {
      const raw = values[sourceName];
      if (targetName === "供应商" || targetName === "到料地址" || targetName === "量产标准物料周期") {
        const text = richCellToText(raw).trim();
        if (text) payload[targetName] = text;
      } else {
        const ms = excelSerialToMs(raw);
        if (ms !== null) payload[targetName] = ms;
      }
    }

    const key = normalizeKey(materialName);
    if (!map.has(key)) map.set(key, []);
    map.get(key).push({
      materialName,
      payload,
    });
  }
  return map;
}

async function listAllRecords(client, withUAT) {
  const result = [];
  let pageToken;
  while (true) {
    const res = await client.bitable.appTableRecord.list(
      {
        path: { app_token: BOM_APP, table_id: BOM_TABLE },
        params: { view_id: BOM_VIEW, page_size: 500, page_token: pageToken },
      },
      withUAT,
    );
    const items = res.data?.items || [];
    result.push(...items);
    if (!res.data?.has_more) break;
    pageToken = res.data?.page_token;
    if (!pageToken) break;
  }
  return result;
}

async function main() {
  const apply = process.argv.includes("--apply");
  ensureDir(OUTPUT_DIR);

  const { client, token, withUAT } = await getClientAndToken();
  const [sheetRows, bomRecords] = await Promise.all([
    fetchSheetRange(token),
    listAllRecords(client, withUAT),
  ]);

  const sourceMap = buildSourceMap(sheetRows);
  const preview = [];
  const updates = [];
  let matched = 0;
  let conflicts = 0;
  let missing = 0;

  for (const record of bomRecords) {
    const fields = record.fields || {};
    const callname = String(fields["CALLNAME"] || "").trim();
    const key = normalizeKey(callname);
    if (!key) {
      preview.push({ record_id: record.record_id || record.id, callname, status: "empty_callname" });
      continue;
    }

    const candidates = sourceMap.get(key) || [];
    if (!candidates.length) {
      missing += 1;
      preview.push({ record_id: record.record_id || record.id, callname, status: "no_match" });
      continue;
    }

    const unique = [];
    for (const item of candidates) {
      if (!unique.some((other) => deepEqual(other.payload, item.payload))) {
        unique.push(item);
      }
    }

    if (unique.length > 1) {
      conflicts += 1;
      preview.push({
        record_id: record.record_id || record.id,
        callname,
        status: "conflict",
        candidates: unique,
      });
      continue;
    }

    const payload = unique[0].payload;
    const updateFields = {};
    for (const fieldName of BOM_TARGET_FIELDS) {
      if (payload[fieldName] !== undefined && payload[fieldName] !== null && payload[fieldName] !== "") {
        updateFields[fieldName] = payload[fieldName];
      }
    }

    matched += 1;
    preview.push({
      record_id: record.record_id || record.id,
      callname,
      source_material_name: unique[0].materialName,
      status: hasAnyValue(updateFields) ? "update" : "matched_but_empty",
      update_fields: updateFields,
    });

    if (hasAnyValue(updateFields)) {
      updates.push({
        id: record.record_id || record.id,
        fields: updateFields,
      });
    }
  }

  const previewPath = path.join(OUTPUT_DIR, "bom_p01_sync_preview.json");
  const updatesPath = path.join(OUTPUT_DIR, "bom_p01_sync_updates.json");
  fs.writeFileSync(previewPath, JSON.stringify(preview, null, 2));
  fs.writeFileSync(updatesPath, JSON.stringify(updates, null, 2));

  const summary = {
    bom_records: bomRecords.length,
    matched,
    conflicts,
    missing,
    updates: updates.length,
    preview_path: previewPath,
    updates_path: updatesPath,
    applied: false,
  };

  if (apply && updates.length) {
    const results = [];
    for (let idx = 0; idx < updates.length; idx += 500) {
      const chunk = updates.slice(idx, idx + 500).map((item) => ({
        record_id: item.id,
        fields: item.fields,
      }));
      const res = await client.bitable.appTableRecord.batchUpdate(
        {
          path: { app_token: BOM_APP, table_id: BOM_TABLE },
          data: { records: chunk },
        },
        withUAT,
      );
      results.push({ code: res.code, msg: res.msg, updated: res.data?.records?.length || 0 });
    }
    summary.applied = true;
    summary.results = results;
  }

  console.log(JSON.stringify(summary, null, 2));
}

main().catch((error) => {
  console.error(error);
  process.exit(1);
});
