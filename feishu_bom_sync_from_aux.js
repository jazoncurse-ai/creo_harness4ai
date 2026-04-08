import fs from "node:fs";
import path from "node:path";
import Lark from "file:///C:/openclaw/nvm/v22.22.0/node_modules/@mi/feishu/node_modules/@larksuiteoapi/node-sdk/lib/index.js";

const AUX_APP = "LPkAbEzcoar37RsmjmncvAHdnae";
const AUX_TABLE = "tblVG78GjIpxTarW";
const AUX_VIEW = "vew08OxhyY";

const BOM_APP = "QuMhbaXvxaEyKlsqpxCcejwenRd";
const BOM_TABLE = "tblFlP9yjx9U3rNH";
const BOM_VIEW = "vewHaUTTFb";

const OUTPUT_DIR = path.resolve("feishu_match_output", "bom_sync");
const AUTH_URL = new URL("file:///C:/Users/%E8%AF%B8%E5%8D%93%E6%88%90/.feishu/auth.json");

const CATEGORY_MAP = {
  FPC: "FPC类",
};

function normalizeName(value) {
  return String(value || "")
    .trim()
    .replace(/[\s_\-./()（）]/g, "")
    .toUpperCase();
}

function deepEqual(a, b) {
  return JSON.stringify(a) === JSON.stringify(b);
}

function uniqueArray(values) {
  return [...new Set(values.filter(Boolean))];
}

function parseNumber(value) {
  if (value === null || value === undefined || value === "") return null;
  const num = Number(value);
  return Number.isFinite(num) ? num : null;
}

function getOptionNames(field) {
  return new Set((field?.property?.options || []).map((item) => item.name));
}

async function getClientAndToken() {
  const auth = JSON.parse(fs.readFileSync(AUTH_URL, "utf8"));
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
    fs.writeFileSync(AUTH_URL, JSON.stringify(auth, null, 2));
    token = auth.access_token;
  }

  return { client, withUAT: Lark.withUserAccessToken(token) };
}

async function listAllFields(client, withUAT, appToken, tableId) {
  const result = [];
  let pageToken;
  while (true) {
    const res = await client.bitable.appTableField.list(
      {
        path: { app_token: appToken, table_id: tableId },
        params: { page_size: 200, page_token: pageToken },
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

async function listAllRecords(client, withUAT, appToken, tableId, viewId) {
  const result = [];
  let pageToken;
  while (true) {
    const res = await client.bitable.appTableRecord.list(
      {
        path: { app_token: appToken, table_id: tableId },
        params: { view_id: viewId, page_size: 500, page_token: pageToken },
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

function ensureDir(dir) {
  fs.mkdirSync(dir, { recursive: true });
}

function buildAuxPayload(record, bomFieldOptions) {
  const fields = record.fields || {};
  const level = fields["层级"] || "";
  const quantity = parseNumber(fields["数量"]);
  const rawCategories = Array.isArray(fields["辅料分类"])
    ? fields["辅料分类"]
    : fields["辅料分类"]
      ? [fields["辅料分类"]]
      : [];
  const mappedCategories = uniqueArray(
    rawCategories.map((item) => CATEGORY_MAP[item] || item).filter((item) => bomFieldOptions.categories.has(item)),
  );
  const domain = bomFieldOptions.domains.has(fields["归属领域"]) ? fields["归属领域"] : "";
  return {
    level: bomFieldOptions.levels.has(level) ? level : "",
    quantity,
    categories: mappedCategories,
    domain,
  };
}

async function main() {
  const apply = process.argv.includes("--apply");
  ensureDir(OUTPUT_DIR);

  const { client, withUAT } = await getClientAndToken();
  const [auxRecords, bomRecords, bomFields] = await Promise.all([
    listAllRecords(client, withUAT, AUX_APP, AUX_TABLE, AUX_VIEW),
    listAllRecords(client, withUAT, BOM_APP, BOM_TABLE, BOM_VIEW),
    listAllFields(client, withUAT, BOM_APP, BOM_TABLE),
  ]);

  const bomFieldMap = Object.fromEntries(bomFields.map((field) => [field.field_name, field]));
  const bomFieldOptions = {
    levels: getOptionNames(bomFieldMap["物料等级"]),
    categories: getOptionNames(bomFieldMap["辅料分类"]),
    domains: getOptionNames(bomFieldMap["归属领域"]),
    isAux: getOptionNames(bomFieldMap["是否为辅料"]),
  };

  const auxByName = new Map();
  for (const record of auxRecords) {
    const fields = record.fields || {};
    const name = fields["名称"] || "";
    const key = normalizeName(name);
    if (!key) continue;
    const payload = buildAuxPayload(record, bomFieldOptions);
    if (!auxByName.has(key)) {
      auxByName.set(key, []);
    }
    auxByName.get(key).push({
      record_id: record.record_id || record.id,
      name,
      payload,
    });
  }

  const preview = [];
  const updates = [];
  let exactMatches = 0;
  let conflicts = 0;
  let missing = 0;

  for (const record of bomRecords) {
    const fields = record.fields || {};
    const materialName = fields["物料名称"] || "";
    const key = normalizeName(materialName);
    if (!key) continue;

    const candidates = auxByName.get(key) || [];
    if (!candidates.length) {
      missing += 1;
      preview.push({
        bom_record_id: record.record_id || record.id,
        bom_name: materialName,
        status: "no_match",
      });
      continue;
    }

    const uniquePayloads = [];
    for (const item of candidates) {
      if (!uniquePayloads.some((payload) => deepEqual(payload.payload, item.payload))) {
        uniquePayloads.push(item);
      }
    }

    if (uniquePayloads.length > 1) {
      conflicts += 1;
      preview.push({
        bom_record_id: record.record_id || record.id,
        bom_name: materialName,
        status: "conflict",
        candidates: uniquePayloads.map((item) => ({
          aux_record_id: item.record_id,
          aux_name: item.name,
          payload: item.payload,
        })),
      });
      continue;
    }

    exactMatches += 1;
    const source = uniquePayloads[0];
    const updateFields = {};
    if (source.payload.level) updateFields["物料等级"] = source.payload.level;
    if (source.payload.quantity !== null) updateFields["单机用量"] = source.payload.quantity;
    if (source.payload.categories.length) updateFields["辅料分类"] = source.payload.categories;
    if (source.payload.domain) updateFields["归属领域"] = source.payload.domain;
    if (bomFieldOptions.isAux.has("是")) updateFields["是否为辅料"] = "是";

    preview.push({
      bom_record_id: record.record_id || record.id,
      bom_name: materialName,
      status: Object.keys(updateFields).length ? "update" : "matched_but_empty",
      source_aux_record_id: source.record_id,
      source_aux_name: source.name,
      update_fields: updateFields,
    });

    if (Object.keys(updateFields).length) {
      updates.push({
        id: record.record_id || record.id,
        fields: updateFields,
      });
    }
  }

  const previewPath = path.join(OUTPUT_DIR, "bom_sync_preview.json");
  const updatesPath = path.join(OUTPUT_DIR, "bom_sync_updates.json");
  fs.writeFileSync(previewPath, JSON.stringify(preview, null, 2));
  fs.writeFileSync(updatesPath, JSON.stringify(updates, null, 2));

  const summary = {
    aux_records: auxRecords.length,
    bom_records: bomRecords.length,
    exact_matches: exactMatches,
    conflicts,
    missing,
    updates: updates.length,
    preview_path: previewPath,
    updates_path: updatesPath,
    applied: false,
  };

  if (apply && updates.length) {
    const results = [];
    for (let i = 0; i < updates.length; i += 500) {
      const chunk = updates.slice(i, i + 500).map((item) => ({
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
      results.push({
        code: res.code,
        msg: res.msg,
        updated: res.data?.records?.length || 0,
      });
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
