const fs = require("fs");
const path = require("path");
const ExcelJS = require("exceljs");
const { createWorker } = require("tesseract.js");

const PRINCIPAL = 6_980_000;
const IMAGE_PATH = path.join(__dirname, "input_images", "20260310-124703.132-18.jpg");
const OUTPUT_XLSX = path.join(__dirname, "trade_records_from_image.xlsx");
const OUTPUT_CSV = path.join(__dirname, "trade_records_from_image.csv");
const OUTPUT_JSON = path.join(__dirname, "trade_records_from_image.json");

function normalizeText(text) {
  return text
    .replace(/\r/g, "")
    .replace(/[，]/g, ",")
    .replace(/[。]/g, ".")
    .replace(/[：]/g, ":")
    .replace(/[（]/g, "(")
    .replace(/[）]/g, ")")
    .replace(/[|]/g, " ")
    .replace(/[“”"]/g, " ")
    .replace(/[‘’']/g, " ")
    .replace(/\u00a0/g, " ")
    .replace(/[^\S\n]+/g, " ")
    .replace(/\n{3,}/g, "\n\n")
    .trim();
}

function splitBlocks(text) {
  const lines = normalizeText(text)
    .split("\n")
    .map((line) => line.trim())
    .filter(Boolean);

  const blocks = [];
  let buffer = [];
  for (const line of lines) {
    buffer.push(line);
    if (/\d{4}[/. -]\d{2}[/. -]\d{2}\s+\d{2}:\d{2}:\d{2}/.test(line)) {
      blocks.push(buffer.join(" "));
      buffer = [];
    }
  }
  if (buffer.length) {
    blocks.push(buffer.join(" "));
  }
  return blocks;
}

function extractTime(block) {
  const m = block.match(/(\d{4})[/. -](\d{2})[/. -](\d{2})\s+(\d{2}:\d{2}:\d{2})/);
  if (!m) return null;
  return `${m[1]}-${m[2]}-${m[3]} ${m[4]}`;
}

function extractSymbol(block) {
  const m = block.toUpperCase().match(/\b([A-Z0-9]{2,15}USDT)\b/);
  return m ? m[1] : null;
}

function extractLeverage(block) {
  const m = block.match(/(\d{1,3})\s*[xX]/);
  return m ? Number(m[1]) : 10;
}

function extractPrice(block) {
  const m = block.match(/(\d{1,3}(?:,\d{3})*(?:\.\d+)?)\s*USDT\b/i);
  if (!m) return null;
  return Number(m[1].replace(/,/g, ""));
}

function extractValue(block, price) {
  const matches = [...block.matchAll(/(\d{1,3}(?:,\d{3})*(?:\.\d+)?)\s*USDT\b/gi)]
    .map((m) => Number(m[1].replace(/,/g, "")))
    .filter((n) => Number.isFinite(n));
  if (!matches.length) return null;
  if (matches.length === 1) return null;
  const candidates = matches.filter((n) => n !== price);
  return candidates.length ? candidates[candidates.length - 1] : null;
}

function extractSide(block) {
  const upper = block.toUpperCase();
  if (/(BUY|LONG)/.test(upper)) return "BUY";
  if (/(SELL|SHORT)/.test(upper)) return "SELL";
  if (/(EA|SEA|STH|SEH|SAH)/.test(upper)) return "SELL";
  return null;
}

function extractPrefixGroup(block) {
  const tokens = block
    .split(/\s+/)
    .map((token) => token.toUpperCase())
    .slice(0, 12);
  const prefix = tokens.find((token) => /^(PAS|PAS\)|PLS|PLS\)|PL\)|PL|PLY|LLY|LAI\))$/.test(token));
  if (/^(PAS|PAS\))$/.test(prefix || "")) return "OPEN";
  if (/^(PLS|PLS\)|PL\)|PL|PLY|LLY|LAI\))$/.test(prefix || "")) return "CLOSE";
  return null;
}

function extractDirectionGroup(block) {
  const upper = block.toUpperCase();
  const tokens = upper.split(/\s+/);
  if (tokens.some((token) => ["EA", "SEA", "SEAH", "£", "A"].includes(token)) || /USDT\s+(EA|SEA|£ A)\s+/.test(upper)) {
    return "SELL_SIDE";
  }
  if (tokens.some((token) => ["=H", "ST", "STH", "SEH", "EH", "S&H"].includes(token)) || /USDT\s+(=H|ST|STH|SEH|EH|S&H)\s+/.test(upper)) {
    return "BUY_SIDE";
  }
  return null;
}

function extractOperation(block) {
  const prefixGroup = extractPrefixGroup(block);
  const directionGroup = extractDirectionGroup(block);
  if (!prefixGroup || !directionGroup) return null;
  if (prefixGroup === "OPEN" && directionGroup === "BUY_SIDE") return "开多";
  if (prefixGroup === "OPEN" && directionGroup === "SELL_SIDE") return "开空";
  if (prefixGroup === "CLOSE" && directionGroup === "BUY_SIDE") return "平空";
  if (prefixGroup === "CLOSE" && directionGroup === "SELL_SIDE") return "平多";
  return null;
}

function parseBlock(block, index) {
  const time = extractTime(block);
  const symbol = extractSymbol(block);
  const leverage = extractLeverage(block);
  const price = extractPrice(block);
  const value = extractValue(block, price);
  if (!time || !symbol || !price || !value || !leverage) {
    return null;
  }

  const quantity = value / price;
  const positionAmount = value / leverage;
  const positionPct = positionAmount / PRINCIPAL;
  return {
    time,
    operation: extractOperation(block),
    side: extractSide(block),
    symbol,
    price,
    quantity,
    leverage,
    value,
    position_amount: positionAmount,
    position_pct: positionPct,
    source_image: path.basename(IMAGE_PATH),
    source_index: index + 1,
    raw_text: block,
  };
}

function dedupeRows(rows) {
  const seen = new Set();
  const result = [];
  for (const row of rows) {
    if (seen.has(row.time)) continue;
    seen.add(row.time);
    result.push(row);
  }
  return result;
}

function toCsv(rows) {
  const headers = [
    "time",
    "operation",
    "side",
    "symbol",
    "price",
    "quantity",
    "leverage",
    "value",
    "position_amount",
    "position_pct",
    "source_image",
    "source_index",
    "raw_text",
  ];
  const escapeCell = (value) => {
    const text = value == null ? "" : String(value);
    if (/[",\n]/.test(text)) return `"${text.replace(/"/g, '""')}"`;
    return text;
  };
  return [
    headers.join(","),
    ...rows.map((row) => headers.map((h) => escapeCell(row[h])).join(",")),
  ].join("\n");
}

async function writeExcel(rows) {
  const workbook = new ExcelJS.Workbook();
  const sheet = workbook.addWorksheet("trades");
  sheet.columns = [
    { header: "time", key: "time", width: 22 },
    { header: "operation", key: "operation", width: 12 },
    { header: "side", key: "side", width: 10 },
    { header: "symbol", key: "symbol", width: 14 },
    { header: "price", key: "price", width: 14 },
    { header: "quantity", key: "quantity", width: 14 },
    { header: "leverage", key: "leverage", width: 10 },
    { header: "value", key: "value", width: 16 },
    { header: "position_amount", key: "position_amount", width: 18 },
    { header: "position_pct", key: "position_pct", width: 14 },
    { header: "source_image", key: "source_image", width: 26 },
    { header: "source_index", key: "source_index", width: 12 },
    { header: "raw_text", key: "raw_text", width: 80 },
  ];
  rows.forEach((row) => sheet.addRow(row));
  sheet.getColumn("price").numFmt = "#,##0.00";
  sheet.getColumn("quantity").numFmt = "#,##0.000000";
  sheet.getColumn("value").numFmt = "#,##0.00";
  sheet.getColumn("position_amount").numFmt = "#,##0.00";
  sheet.getColumn("position_pct").numFmt = "0.00%";
  sheet.views = [{ state: "frozen", ySplit: 1 }];
  await workbook.xlsx.writeFile(OUTPUT_XLSX);
}

async function main() {
  const worker = await createWorker("eng");
  const { data } = await worker.recognize(IMAGE_PATH);
  await worker.terminate();

  const blocks = splitBlocks(data.text);
  const parsed = blocks
    .map((block, index) => parseBlock(block, index))
    .filter(Boolean)
    .sort((a, b) => a.time.localeCompare(b.time));
  const deduped = dedupeRows(parsed);

  fs.writeFileSync(OUTPUT_JSON, JSON.stringify(deduped, null, 2), "utf8");
  fs.writeFileSync(OUTPUT_CSV, toCsv(deduped), "utf8");
  await writeExcel(deduped);

  console.log(JSON.stringify({
    image: IMAGE_PATH,
    raw_block_count: blocks.length,
    parsed_count: parsed.length,
    deduped_count: deduped.length,
    output_xlsx: OUTPUT_XLSX,
    output_csv: OUTPUT_CSV,
    output_json: OUTPUT_JSON,
  }, null, 2));
}

main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
