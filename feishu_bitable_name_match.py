import argparse
import csv
import json
import re
import subprocess
import sys
from difflib import SequenceMatcher
from pathlib import Path


AUX_APP = "LPkAbEzcoar37RsmjmncvAHdnae"
AUX_TABLE = "tblVG78GjIpxTarW"
AUX_VIEW = "vew08OxhyY"

BOM_APP = "ESuQbqty8aq11FsyVWMcT8fynY4"
BOM_TABLE = "tbl26pRFG3Gj9txr"
BOM_VIEW = "vewHaUTTFb"

OUTPUT_DIR = Path(__file__).with_name("feishu_match_output")
FEISHU_CMD = Path(r"C:\nvm4w\nodejs\feishu.cmd")
NODE_EXE = Path(r"C:\nvm4w\nodejs\node.exe")
FEISHU_CLIENT_FACTORY = "file:///C:/openclaw/nvm/v22.22.0/node_modules/@mi/feishu/dist/src/auth/client-factory.js"


def run_feishu_json(args):
    cmd = [str(FEISHU_CMD if FEISHU_CMD.exists() else "feishu"), *args]
    proc = subprocess.run(
        cmd,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if proc.returncode != 0:
        raise RuntimeError(
            f"Command failed ({proc.returncode}): {' '.join(cmd)}\nSTDERR:\n{proc.stderr}\nSTDOUT:\n{proc.stdout}"
        )
    stdout = proc.stdout.strip()
    if not stdout:
        raise RuntimeError(f"Empty JSON response from: {' '.join(cmd)}\nSTDERR:\n{proc.stderr}")
    try:
        return json.loads(stdout)
    except json.JSONDecodeError as exc:
        raise RuntimeError(
            f"Failed to parse JSON from: {' '.join(cmd)}\nSTDERR:\n{proc.stderr}\nSTDOUT:\n{proc.stdout}"
        ) from exc


def fetch_all_records(app_token, table_id, view_id):
    all_records = []
    page_token = None
    while True:
        args = [
            "bitable",
            "records",
            app_token,
            table_id,
            "--view-id",
            view_id,
            "--page-size",
            "500",
        ]
        if page_token:
            args.extend(["--page-token", page_token])
        payload = run_feishu_json(args)
        all_records.extend(payload.get("records", []))
        if not payload.get("has_more"):
            break
        page_token = payload.get("page_token")
        if not page_token:
            break
    return all_records


def normalize_name(value):
    text = (value or "").strip().upper()
    text = re.sub(r"\.(ASM|PRT)$", "", text)
    text = text.replace("&", " AND ")
    text = re.sub(r"[^A-Z0-9]+", " ", text)
    text = re.sub(r"\bROME\b", " ", text)
    text = re.sub(r"\s+", " ", text).strip()
    return text


def normalize_generic_text(value):
    text = (value or "").strip().upper()
    text = re.sub(r"[\s\-_./]+", "", text)
    text = re.sub(r"[^\w\u4e00-\u9fff]", "", text)
    return text


def extract_numbers(value):
    return re.findall(r"\d+", (value or "").upper())


def tokenize(value):
    return [token for token in normalize_name(value).split(" ") if token]


def similarity(source, target):
    source_norm = normalize_name(source)
    target_norm = normalize_name(target)
    if not source_norm or not target_norm:
        return 0.0
    if source_norm == target_norm:
        return 1.0

    src_tokens = tokenize(source)
    tgt_tokens = tokenize(target)
    src_set = set(src_tokens)
    tgt_set = set(tgt_tokens)

    seq_ratio = SequenceMatcher(None, source_norm, target_norm).ratio()
    overlap = len(src_set & tgt_set) / max(len(src_set), len(tgt_set), 1)
    coverage = len(src_set & tgt_set) / max(len(src_set), 1)
    prefix_bonus = 0.08 if target_norm.startswith(source_norm) or source_norm.startswith(target_norm) else 0.0
    contains_bonus = 0.05 if source_norm in target_norm or target_norm in source_norm else 0.0

    score = 0.55 * seq_ratio + 0.25 * overlap + 0.15 * coverage + prefix_bonus + contains_bonus
    return min(score, 0.999)


def text_similarity(source, target):
    source_norm = normalize_generic_text(source)
    target_norm = normalize_generic_text(target)
    if not source_norm or not target_norm:
        return 0.0
    if source_norm == target_norm:
        return 1.0
    return SequenceMatcher(None, source_norm, target_norm).ratio()


def best_match(english_name, aux_text, bom_candidates):
    ranked = []
    source_numbers = set(extract_numbers(english_name))
    for item in bom_candidates:
        drawing_score = similarity(english_name, item["drawing_name"])
        material_score = text_similarity(aux_text, item["material_name"])
        target_numbers = set(extract_numbers(item["drawing_name"]))
        penalty = 0.0
        if source_numbers and target_numbers and not source_numbers.issubset(target_numbers):
            penalty += 0.10
        score = 0.70 * drawing_score + 0.30 * material_score - penalty
        score = max(score, 0.0)
        ranked.append((score, item))
    ranked.sort(key=lambda pair: pair[0], reverse=True)
    top_score, top_item = ranked[0]
    second_score = ranked[1][0] if len(ranked) > 1 else 0.0
    margin = top_score - second_score
    return top_score, margin, top_item, ranked[:3]


def decide_update(score, margin, min_score):
    if score >= 0.97:
        return True, "exact_or_near_exact"
    if score >= 0.90:
        return True, "high_confidence"
    if score >= min_score and margin >= 0.02:
        return True, "good_with_clear_margin"
    return False, "low_confidence"


def write_preview(rows):
    OUTPUT_DIR.mkdir(exist_ok=True)
    preview_path = OUTPUT_DIR / "aux_bom_match_preview.csv"
    with preview_path.open("w", newline="", encoding="utf-8-sig") as handle:
        writer = csv.DictWriter(
            handle,
            fieldnames=[
                "record_id",
                "英文名称",
                "当前名称",
                "候选图纸名称",
                "候选物料名称",
                "score",
                "margin",
                "decision",
                "reason",
                "top3",
            ],
        )
        writer.writeheader()
        writer.writerows(rows)
    return preview_path


def chunked(items, size):
    for idx in range(0, len(items), size):
        yield items[idx : idx + size]


def batch_update(records):
    OUTPUT_DIR.mkdir(exist_ok=True)
    updates_path = OUTPUT_DIR / "aux_bom_updates.json"
    with updates_path.open("w", encoding="utf-8") as handle:
        json.dump(records, handle, ensure_ascii=False, indent=2)

    js_source = f"""
import fs from 'node:fs';
import {{ getAuthenticatedClient }} from '{FEISHU_CLIENT_FACTORY}';

const appToken = {json.dumps(AUX_APP)};
const tableId = {json.dumps(AUX_TABLE)};
const updatesPath = {json.dumps(str(updates_path))};
const updates = JSON.parse(fs.readFileSync(updatesPath, 'utf8'));
const {{ client, withUAT }} = await getAuthenticatedClient();
const results = [];

for (let i = 0; i < updates.length; i += 500) {{
  const chunk = updates.slice(i, i + 500).map(item => ({{ record_id: item.id, fields: item.fields }}));
  const res = await client.bitable.appTableRecord.batchUpdate({{
    path: {{ app_token: appToken, table_id: tableId }},
    data: {{ records: chunk }},
  }}, withUAT);
  results.push({{ code: res.code, updated: res.data?.records?.length ?? 0, msg: res.msg }});
}}

console.log(JSON.stringify({{ updates: updates.length, results }}, null, 2));
"""
    proc = subprocess.run(
        [str(NODE_EXE), "--input-type=module", "-"],
        input=js_source,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"Node batch update failed:\nSTDERR:\n{proc.stderr}\nSTDOUT:\n{proc.stdout}")
    stdout = proc.stdout.strip()
    if not stdout:
        raise RuntimeError(f"Empty batch update response from Node.\nSTDERR:\n{proc.stderr}")
    return updates_path, json.loads(stdout)


def main():
    parser = argparse.ArgumentParser(description="Match aux English names to BOM drawing names and fill 名称.")
    parser.add_argument("--apply", action="store_true", help="Write updates back to Feishu")
    parser.add_argument(
        "--overwrite-non-empty",
        action="store_true",
        help="Also overwrite rows whose 名称 is already populated",
    )
    parser.add_argument(
        "--min-score",
        type=float,
        default=0.75,
        help="Minimum score for non-high-confidence updates",
    )
    parser.add_argument(
        "--target-field",
        default="名称",
        help="Field to update in aux table",
    )
    parser.add_argument(
        "--target-value",
        choices=["material_name", "drawing_name"],
        default="material_name",
        help="Matched value to write back",
    )
    args = parser.parse_args()

    aux_records = fetch_all_records(AUX_APP, AUX_TABLE, AUX_VIEW)
    bom_records = fetch_all_records(BOM_APP, BOM_TABLE, BOM_VIEW)

    bom_candidates = []
    for record in bom_records:
        fields = record.get("fields", {})
        drawing_name = (fields.get("图纸名称") or "").strip()
        material_name = (fields.get("物料名称") or "").strip()
        if drawing_name and material_name:
            bom_candidates.append(
                {
                    "record_id": record.get("record_id") or record.get("id"),
                    "drawing_name": drawing_name,
                    "material_name": material_name,
                }
            )

    if not bom_candidates:
        raise RuntimeError("No BOM candidates found.")

    preview_rows = []
    updates = []
    stats = {
        "aux_total": len(aux_records),
        "aux_with_english_name": 0,
        "already_named": 0,
        "recommended_updates": 0,
        "skipped_low_confidence": 0,
        "skipped_existing_name": 0,
    }

    for record in aux_records:
        fields = record.get("fields", {})
        english_name = (fields.get("英文名称") or "").strip()
        aux_text = (fields.get("文本") or "").strip()
        current_name = (fields.get("名称") or "").strip()
        if not english_name:
            continue
        stats["aux_with_english_name"] += 1
        if current_name:
            stats["already_named"] += 1

        score, margin, best, top3 = best_match(english_name, aux_text, bom_candidates)
        should_update, reason = decide_update(score, margin, args.min_score)
        decision = "update" if should_update else "skip"
        if current_name and not args.overwrite_non_empty:
            should_update = False
            decision = "skip"
            reason = "existing_name"
            stats["skipped_existing_name"] += 1
        elif should_update:
            stats["recommended_updates"] += 1
            write_value = best["material_name"] if args.target_value == "material_name" else best["drawing_name"]
            updates.append(
                {
                    "id": record.get("record_id") or record.get("id"),
                    "fields": {
                        args.target_field: write_value,
                    },
                }
            )
        else:
            stats["skipped_low_confidence"] += 1

        preview_rows.append(
            {
                "record_id": record.get("record_id") or record.get("id"),
                "英文名称": english_name,
                "当前名称": current_name,
                "候选图纸名称": best["drawing_name"],
                "候选物料名称": best["material_name"],
                "score": f"{score:.4f}",
                "margin": f"{margin:.4f}",
                "decision": decision,
                "reason": reason,
                "top3": " | ".join(
                    f"{item['drawing_name']} => {item['material_name']} ({candidate_score:.4f})"
                    for candidate_score, item in top3
                ),
            }
        )

    safe_target = re.sub(r"[^\w\u4e00-\u9fff-]+", "_", args.target_field)
    global OUTPUT_DIR
    OUTPUT_DIR = OUTPUT_DIR / safe_target
    OUTPUT_DIR.mkdir(exist_ok=True)

    preview_path = write_preview(preview_rows)
    summary = {
        "stats": stats,
        "preview_path": str(preview_path),
        "apply": args.apply,
    }

    if args.apply and updates:
        updates_path, results = batch_update(updates)
        summary["updates_path"] = str(updates_path)
        summary["batch_update_results"] = results
    elif args.apply:
        summary["updates_path"] = None
        summary["batch_update_results"] = []

    print(json.dumps(summary, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(str(exc), file=sys.stderr)
        sys.exit(1)
