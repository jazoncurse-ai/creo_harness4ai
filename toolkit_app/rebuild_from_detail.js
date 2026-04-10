const fs = require("fs");
const path = require("path");

const QUEUE_DIR = "D:\\PTC\\CodexToolkitBridge\\queue";
const DETAIL_FILE = path.join(QUEUE_DIR, "current_model_detail.txt");
const ANALYSIS_FILE = path.join(QUEUE_DIR, "current_model_analysis.txt");
const OUTPUT_ACTIONS = path.join(QUEUE_DIR, "pending_actions_rebuild_from_detail.txt");
const OUTPUT_ACTIONS_DEFAULT = path.join(QUEUE_DIR, "pending_actions.txt");
const OUTPUT_REPORT = path.join(QUEUE_DIR, "rebuild_from_detail_report.txt");
const OUTPUT_PROFILE = path.join(QUEUE_DIR, "rebuild_screw_head_profile.json");
const OUTPUT_REVOLVE_SECTION = path.join(QUEUE_DIR, "rebuild_current_revolve_section.json");
const OUTPUT_HELICAL_SWEEP = path.join(QUEUE_DIR, "rebuild_current_helical_sweep.json");
const REVOLVE_SECTION_MIRROR_Y = true;

function parseKeyValueLines(text) {
  return text
    .split(/\r?\n/)
    .map((line) => line.trim())
    .filter(Boolean)
    .filter((line) => line.includes("="))
    .map((line) => {
      const index = line.indexOf("=");
      return [line.slice(0, index), line.slice(index + 1)];
    });
}

function ensureFile(filePath) {
  if (!fs.existsSync(filePath)) {
    throw new Error(`Missing file: ${filePath}`);
  }
}

function parseDetailFile(filePath) {
  const text = fs.readFileSync(filePath, "utf8");
  const entries = parseKeyValueLines(text);
  const result = {
    part: "",
    summary: {},
    features: new Map(),
  };

  for (const [key, value] of entries) {
    if (key === "part") {
      result.part = value;
      continue;
    }

    if (key.startsWith("summary.")) {
      result.summary[key.slice("summary.".length)] = value;
      continue;
    }

    const featureMatch = /^feature\.(\d+)\.(.+)$/.exec(key);
    if (!featureMatch) {
      continue;
    }

    const index = Number(featureMatch[1]);
    const tail = featureMatch[2];
    const feature = result.features.get(index) || {
      index,
      sections: new Map(),
    };

    const sectionMatch = /^section\.(\d+)\.(.+)$/.exec(tail);
    if (!sectionMatch) {
      feature[tail] = value;
      result.features.set(index, feature);
      continue;
    }

    const sectionIndex = Number(sectionMatch[1]);
    const sectionTail = sectionMatch[2];
    const section = feature.sections.get(sectionIndex) || {
      index: sectionIndex,
      entities: new Map(),
    };

    const entityMatch = /^entity\.(\d+)$/.exec(sectionTail);
    if (entityMatch) {
      section.entities.set(Number(entityMatch[1]), value);
    } else {
      section[sectionTail] = value;
    }

    feature.sections.set(sectionIndex, section);
    result.features.set(index, feature);
  }

  result.features = [...result.features.values()].sort((a, b) => a.index - b.index);
  for (const feature of result.features) {
    feature.sections = [...feature.sections.values()].sort((a, b) => a.index - b.index);
    for (const section of feature.sections) {
      section.entities = [...section.entities.entries()]
        .sort((a, b) => a[0] - b[0])
        .map(([, value]) => value);
    }
  }

  return result;
}

function parseAnalysisFile(filePath) {
  if (!fs.existsSync(filePath)) {
    return {};
  }
  const text = fs.readFileSync(filePath, "utf8");
  return Object.fromEntries(parseKeyValueLines(text));
}

function parseDimensions(dimensionsLine) {
  if (!dimensionsLine || dimensionsLine === "(none)") {
    return [];
  }

  return dimensionsLine
    .split(",")
    .map((token) => token.trim())
    .map((token) => {
      const match = /^([^=]+)=(-?\d+(?:\.\d+)?)$/.exec(token);
      if (!match) {
        return null;
      }
      return {
        name: match[1],
        value: Number(match[2]),
      };
    })
    .filter(Boolean);
}

function parseEntityFields(entityLine) {
  return Object.fromEntries(
    entityLine
      .split(";")
      .map((token) => token.trim())
      .filter(Boolean)
      .map((token) => {
        const colonIndex = token.indexOf(":");
        const equalsIndex = token.indexOf("=");
        let index = -1;

        if (colonIndex >= 0 && equalsIndex >= 0) {
          index = Math.min(colonIndex, equalsIndex);
        } else if (colonIndex >= 0) {
          index = colonIndex;
        } else {
          index = equalsIndex;
        }

        return index < 0 ? [token, ""] : [token.slice(0, index), token.slice(index + 1)];
      })
  );
}

function parsePointTuple(text) {
  const match = /^\((-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)\)$/.exec(text || "");
  if (!match) {
    return null;
  }
  return { x: Number(match[1]), y: Number(match[2]) };
}

function readFeatureXml(feature) {
  if (!feature.raw_tree_xml || feature.raw_tree_xml === "(none)") {
    return "";
  }
  try {
    return fs.readFileSync(feature.raw_tree_xml, "utf8");
  } catch {
    return "";
  }
}

function extractXmlTagValue(xml, tagName) {
  const match = new RegExp(`<${tagName}[^>]*>([\\s\\S]*?)<\\/${tagName}>`).exec(xml);
  return match ? match[1].trim() : "";
}

function classifyFeature(feature) {
  const xml = readFeatureXml(feature);
  const dimensions = parseDimensions(feature.dimensions);
  return {
    ...feature,
    xml,
    dimensionsParsed: dimensions,
    featureForm: extractXmlTagValue(xml, "PRO_E_FEATURE_FORM"),
    stdDirection: extractXmlTagValue(xml, "PRO_E_STD_DIRECTION"),
    extDepthTo: extractXmlTagValue(xml, "PRO_E_EXT_DEPTH_TO_VALUE"),
    extDepthFrom: extractXmlTagValue(xml, "PRO_E_EXT_DEPTH_FROM_VALUE"),
    sweepPitch: extractXmlTagValue(xml, "PRO_E_HLSWP_PITCH_VAL"),
    revolveAxis: extractXmlTagValue(xml, "PRO_E_REVOLVE_AXIS"),
    removeMaterial: extractXmlTagValue(xml, "PRO_E_REMOVE_MATERIAL"),
  };
}

function pickCircularProtrusions(features) {
  return features
    .filter((feature) => feature.type === "protrusion")
    .filter((feature) => feature.sections.some((section) => section.entities.some((entry) => /type:5/.test(entry))))
    .sort((a, b) => a.index - b.index);
}

function pickThreadLikeCuts(features) {
  return features
    .filter((feature) => feature.type === "cut")
    .filter((feature) => feature.featureForm.includes("PRO_SWEEP") || feature.sweepPitch)
    .sort((a, b) => a.index - b.index);
}

function pickSlotCut(features) {
  return features
    .filter((feature) => feature.type === "cut")
    .filter((feature) => !feature.featureForm.includes("PRO_SWEEP") && !feature.featureForm.includes("PRO_REVOLVE"))
    .filter((feature) => feature.dimensionsParsed.some((item) => item.value > 0 && item.value <= 1.0))
    .sort((a, b) => a.index - b.index)[0];
}

function pickRounds(features) {
  return features
    .filter((feature) => feature.type === "round")
    .map((feature) => ({
      feature,
      radius: feature.dimensionsParsed[0]?.value ?? null,
    }))
    .filter((item) => item.radius !== null)
    .sort((a, b) => a.feature.index - b.feature.index);
}

function buildPolygonProfileJson(radius, sides) {
  const vertices = [];
  const edges = [];
  const loopIds = [];

  for (let i = 0; i < sides; i += 1) {
    const angle = (Math.PI * 2 * i) / sides;
    vertices.push({
      id: `v${i + 1}`,
      x: Number((Math.cos(angle) * radius).toFixed(6)),
      y: Number((Math.sin(angle) * radius).toFixed(6)),
    });
  }

  for (let i = 0; i < sides; i += 1) {
    const next = (i + 1) % sides;
    edges.push({
      id: `e${i + 1}`,
      kind: "line",
      start: `v${i + 1}`,
      end: `v${next + 1}`,
    });
    loopIds.push(`e${i + 1}`);
  }

  return {
    version: "brep-2d.v1",
    units: "mm",
    vertices,
    edges,
    loops: [
      {
        id: "outer",
        edge_ids: loopIds,
      },
    ],
    profile: {
      outer_loop: "outer",
      inner_loops: [],
    },
  };
}

function buildRevolveSectionJson(section) {
  const entities = [];
  const mapY = (value) => (REVOLVE_SECTION_MIRROR_Y ? -value : value);
  const mapArcAngles = (start, end) => {
    if (!REVOLVE_SECTION_MIRROR_Y) {
      return { startAngle: start, endAngle: end };
    }
    // Y-mirror flips handedness: reverse parameter direction to keep the same minor arc segment.
    return { startAngle: -end, endAngle: -start };
  };

  for (const entry of section?.entities || []) {
    const fields = parseEntityFields(entry);
    const typeId = Number(fields.type);
    const projection = Number(fields.projection || "0");

    if (typeId === 2 || typeId === 3) {
      const end1 = parsePointTuple(fields.end1);
      const end2 = parsePointTuple(fields.end2);
      if (!end1 || !end2) {
        continue;
      }
      entities.push({
        kind: typeId === 3 ? "centerline" : "line",
        x1: end1.x,
        y1: mapY(end1.y),
        x2: end2.x,
        y2: mapY(end2.y),
        projection,
      });
      continue;
    }

    if (typeId === 4) {
      const center = parsePointTuple(fields.center);
      const sourceStart = Number(fields.start || "0");
      const sourceEnd = Number(fields.end || "0");
      const mappedAngles = mapArcAngles(sourceStart, sourceEnd);
      if (!center) {
        continue;
      }
      entities.push({
        kind: "arc",
        center_x: center.x,
        center_y: mapY(center.y),
        radius: Number(fields.radius || "0"),
        start_angle: mappedAngles.startAngle,
        end_angle: mappedAngles.endAngle,
        projection,
      });
    }
  }

  return {
    version: "revolve-section.v1",
    units: "mm",
    entities,
  };
}

function buildHelicalSweepJson(feature) {
  const pathSection = feature?.sections?.[0];
  const profileSection = feature?.sections?.[1];
  const pathEntities = [];
  const profileEntities = [];
  const refs = inferSectionReferenceNames(profileSection || pathSection, "TOP", "RIGHT");

  for (const entry of pathSection?.entities || []) {
    const fields = parseEntityFields(entry);
    const typeId = Number(fields.type);
    const projection = Number(fields.projection || "0");

    if (typeId === 2 || typeId === 3) {
      const end1 = parsePointTuple(fields.end1);
      const end2 = parsePointTuple(fields.end2);
      if (!end1 || !end2) {
        continue;
      }
      pathEntities.push({
        kind: typeId === 3 ? "centerline" : "line",
        x1: end1.x,
        y1: end1.y,
        x2: end2.x,
        y2: end2.y,
        projection,
      });
      continue;
    }

    if (typeId === 4) {
      const center = parsePointTuple(fields.center);
      if (!center) {
        continue;
      }
      pathEntities.push({
        kind: "arc",
        center_x: center.x,
        center_y: center.y,
        radius: Number(fields.radius || "0"),
        start_angle: Number(fields.start || "0"),
        end_angle: Number(fields.end || "0"),
        projection,
      });
    }
  }

  for (const entry of profileSection?.entities || []) {
    const fields = parseEntityFields(entry);
    const typeId = Number(fields.type);
    const projection = Number(fields.projection || "0");

    if (projection === 1) {
      continue;
    }

    if (typeId === 2 || typeId === 3) {
      const end1 = parsePointTuple(fields.end1);
      const end2 = parsePointTuple(fields.end2);
      if (!end1 || !end2) {
        continue;
      }
      profileEntities.push({
        kind: typeId === 3 ? "centerline" : "line",
        x1: end1.x,
        y1: end1.y,
        x2: end2.x,
        y2: end2.y,
      });
    }
  }

  return {
    version: "helical-sweep-cut.v1",
    units: "mm",
    pitch: Number(feature?.sweepPitch || "0"),
    feature_form: feature?.featureForm || "",
    remove_material: feature?.removeMaterial || "",
    reference: refs.reference,
    orient_reference: refs.orientReference,
    axis_reference: feature?.revolveAxis || "",
    dimensions: Object.fromEntries((feature?.dimensionsParsed || []).map((item) => [item.name, item.value])),
    path_section: {
      shape: Number(pathSection?.shape || "0"),
      entities: pathEntities,
    },
    profile_section: {
      shape: Number(profileSection?.shape || "0"),
      entities: profileEntities,
    },
  };
}

function inferSectionReferenceNames(section, fallbackReference, fallbackOrientReference) {
  const projectedNames = [];

  for (const entry of section?.entities || []) {
    const fields = parseEntityFields(entry);
    if (Number(fields.projection || "0") !== 1) {
      continue;
    }
    if (fields.name && fields.name !== "(unnamed)") {
      projectedNames.push(fields.name);
    }
  }

  const uniqueNames = [...new Set(projectedNames)];
  return {
    reference: uniqueNames[1] || fallbackReference,
    orientReference: uniqueNames[0] || fallbackOrientReference,
  };
}

function inferRevolveReferenceNames(section) {
  const projectedNames = [];

  for (const entry of section?.entities || []) {
    const fields = parseEntityFields(entry);
    if (Number(fields.projection || "0") !== 1) {
      continue;
    }
    if (fields.name && fields.name !== "(unnamed)") {
      projectedNames.push(fields.name);
    }
  }

  const uniqueNames = [...new Set(projectedNames)];
  const reference = uniqueNames[0] || "RIGHT";
  const orientReference =
    uniqueNames[1] ||
    (reference === "RIGHT" ? "FRONT" : "RIGHT");

  return { reference, orientReference };
}

function writeBestEffortProfile(radius) {
  const profile = buildPolygonProfileJson(radius, 24);
  fs.writeFileSync(OUTPUT_PROFILE, `${JSON.stringify(profile, null, 2)}\n`, "utf8");
}

function writeRevolveSection(section) {
  const profile = buildRevolveSectionJson(section);
  fs.writeFileSync(OUTPUT_REVOLVE_SECTION, `${JSON.stringify(profile, null, 2)}\n`, "utf8");
  return profile;
}

function writeHelicalSweep(feature) {
  const profile = buildHelicalSweepJson(feature);
  fs.writeFileSync(OUTPUT_HELICAL_SWEEP, `${JSON.stringify(profile, null, 2)}\n`, "utf8");
  return profile;
}

function normalizeStdDirection(rawValue, defaultValue = 1) {
  if (rawValue === undefined || rawValue === null || rawValue === "") {
    return defaultValue;
  }
  const parsed = Number(rawValue);
  return parsed === -1 ? -1 : 1;
}

function generateRebuild(detail, analysis) {
  const features = detail.features.map(classifyFeature);
  const circularProtrusions = pickCircularProtrusions(features);
  const threadCuts = pickThreadLikeCuts(features);
  const slotCut = pickSlotCut(features);
  const rounds = pickRounds(features);
  const chamfer = features.find((feature) => feature.type === "chamfer");
  const advancedCuts = features
    .filter((feature) => feature.type === "cut")
    .filter((feature) => feature.featureForm.includes("PRO_SWEEP") || feature.featureForm.includes("PRO_REVOLVE"));
  const revolveCut = advancedCuts.find((feature) => feature.featureForm.includes("PRO_REVOLVE"));
  const gaps = [];
  const actions = [];

  if (circularProtrusions.length < 2) {
    gaps.push("Could not stably identify both circular protrusions from detail; shaft/head split is incomplete.");
  }

  const shaft = circularProtrusions[0];
  const head = circularProtrusions[1];

  const shaftDiameter = shaft?.dimensionsParsed[0]?.value ?? null;
  const shaftLength = Number(shaft?.extDepthTo || shaft?.dimensionsParsed[1]?.value || 0);
  const headDiameter = head?.dimensionsParsed[0]?.value ?? null;
  const headHeight = Number(head?.extDepthTo || head?.dimensionsParsed[1]?.value || 0);

  if (!shaftDiameter || !shaftLength) {
    gaps.push("Shaft cylinder dimensions are still incomplete in detail data.");
  }
  if (!headDiameter || !headHeight) {
    gaps.push("Head cylinder dimensions are still incomplete in detail data.");
  }

  const rebuildName = `detail_rebuild_${detail.part || "part"}`;
  actions.push(`action=create_part;name=${rebuildName};`);

  if (shaftDiameter && shaftLength) {
    const shaftRefs = inferSectionReferenceNames(shaft?.sections?.[0], "TOP", "RIGHT");
    const shaftDirection = normalizeStdDirection(shaft?.stdDirection, 1);
    actions.push(
      `action=create_plane_sketch_extrude;profile=circle;reference=${shaftRefs.reference};offset=0;orient_reference=${shaftRefs.orientReference};orient_offset=0;length=${shaftDiameter.toFixed(3)};width=0.000;height=${shaftLength.toFixed(3)};direction=${shaftDirection};`
    );
  }

  if (headDiameter && headHeight) {
    const headRefs = inferSectionReferenceNames(head?.sections?.[0], "TOP", "RIGHT");
    const headDirection = normalizeStdDirection(head?.stdDirection, 1);
    actions.push(
      `action=create_plane_sketch_extrude;profile=circle;reference=${headRefs.reference};offset=0;orient_reference=${headRefs.orientReference};orient_offset=0;length=${headDiameter.toFixed(3)};width=0.000;height=${headHeight.toFixed(3)};direction=${headDirection};`
    );
  }

  if (slotCut) {
    const dimensionValues = slotCut.dimensionsParsed.map((item) => item.value).sort((a, b) => a - b);
    const slotWidth = dimensionValues.find((value) => value > 0 && value <= 0.35) ?? null;
    const slotLength = dimensionValues.find((value) => value >= 0.45 && value <= 0.8) ?? null;
    if (slotWidth && slotLength) {
      actions.push(`action=cut_slot;slot_width=${slotWidth.toFixed(3)};slot_length=${slotLength.toFixed(3)};placement=center;`);
    } else {
      gaps.push("A slot-like cut was detected, but width/length are still ambiguous.");
    }
  } else {
    gaps.push("No simple linear slot cut was found; current cut signatures still look sweep/revolve-driven.");
  }

  const modelingFeatures = features.filter((feature) =>
    ["protrusion", "cut", "round", "chamfer"].includes(feature.type)
  );

  let roundActionCount = 0;
  const deferredRoundActions = [];
  for (const feature of modelingFeatures) {
    if (feature.index === shaft?.index || feature.index === head?.index) {
      continue;
    }

    if (feature.type === "chamfer") {
      const chamferSize = feature.dimensionsParsed[0]?.value ?? null;
      if (chamferSize && chamferSize > 0) {
        actions.push(`action=chamfer_edge;size=${chamferSize.toFixed(3)};`);
        gaps.push(
          `Chamfer action emitted from feature.${feature.index} with size=${chamferSize.toFixed(3)}; current queue parser accepts it, but execution is still pending toolkit-side implementation.`
        );
      } else {
        gaps.push(`Chamfer detected at feature.${feature.index}, but chamfer size is missing in extracted dimensions.`);
      }
      continue;
    }

    if (feature.type === "cut" && feature.featureForm.includes("PRO_SWEEP")) {
      writeHelicalSweep(feature);
      gaps.push(
        `Helical sweep at feature.${feature.index} was parsed, but queue emission is temporarily disabled to avoid current Creo-side deadlock; input prepared at ${OUTPUT_HELICAL_SWEEP}.`
      );
      continue;
    }

    if (feature.type === "cut" && feature.featureForm.includes("PRO_REVOLVE") && feature.sections?.[0]) {
      const revolveRefs = inferRevolveReferenceNames(feature.sections[0]);
      const revolveProfile = writeRevolveSection(feature.sections[0]);
      const revolveAngle = feature.dimensionsParsed.find((item) => item.value >= 180)?.value ?? 360;
      if (revolveProfile.entities.length >= 3) {
        actions.push(
          `action=create_revolve_cut_json;reference=${revolveRefs.reference};orient_reference=${revolveRefs.orientReference};section_json_file=${OUTPUT_REVOLVE_SECTION};angle=${revolveAngle.toFixed(3)};`
        );
      } else {
        gaps.push(`Revolve cut at feature.${feature.index} was detected, but extracted section entities are still insufficient for a stable JSON section.`);
      }
      continue;
    }

    if (feature.type === "round") {
      const radius = feature.dimensionsParsed[0]?.value;
      if (!radius) {
        continue;
      }
      if (roundActionCount === 0) {
        deferredRoundActions.push(`action=create_primary_round;radius=${radius.toFixed(3)};`);
      } else if (roundActionCount === 1) {
        deferredRoundActions.push(`action=create_secondary_round;radius=${radius.toFixed(3)};`);
      } else if (roundActionCount === 2) {
        deferredRoundActions.push(`action=create_tertiary_round;radius=${radius.toFixed(3)};`);
      } else {
        gaps.push(`Round detected at feature.${feature.index} with radius=${radius.toFixed(3)}, but the current queue interface only packages three round passes.`);
      }
      roundActionCount += 1;
    }
  }

  for (const roundAction of deferredRoundActions) {
    actions.push(roundAction);
  }

  if (threadCuts.length > 0) {
    const pitch = threadCuts[0].sweepPitch || "unknown";
    gaps.push(`Detected ${threadCuts.length} sweep/thread-like cut(s); first pitch=${pitch}. Helical sweep execution still needs Creo-side validation.`);
  }

  actions.push(`action=save_model;suggestedName=${rebuildName};`);

  const reportLines = [
    "mode=rebuild_from_detail",
    `part=${detail.part || "(unknown)"}`,
    `summary.inferred_method=${detail.summary.inferred_method || analysis.inferred_modeling_method || "(unknown)"}`,
    `summary.feature_chain=${detail.summary.feature_chain || "(none)"}`,
    `detected.shaft_diameter=${shaftDiameter ?? "(missing)"}`,
    `detected.shaft_length=${shaftLength || "(missing)"}`,
    `detected.head_diameter=${headDiameter ?? "(missing)"}`,
    `detected.head_height=${headHeight || "(missing)"}`,
    `detected.slot_feature=${slotCut ? `feature.${slotCut.index}` : "(not_stably_mapped)"}`,
    `detected.revolve_cut=${revolveCut ? `feature.${revolveCut.index}` : "(none)"}`,
    `detected.round_count=${rounds.length}`,
    `detected.chamfer=${chamfer ? `feature.${chamfer.index}` : "(none)"}`,
    `detected.thread_like_cuts=${threadCuts.map((feature) => feature.index).join(",") || "(none)"}`,
    `detected.advanced_cuts=${advancedCuts.map((feature) => `${feature.index}:${feature.featureForm || "unknown"}`).join(",") || "(none)"}`,
    `output.actions_file=${OUTPUT_ACTIONS}`,
    `output.profile_json=${fs.existsSync(OUTPUT_PROFILE) ? OUTPUT_PROFILE : "(none)"}`,
    `output.revolve_section_json=${fs.existsSync(OUTPUT_REVOLVE_SECTION) ? OUTPUT_REVOLVE_SECTION : "(none)"}`,
    `output.helical_sweep_json=${fs.existsSync(OUTPUT_HELICAL_SWEEP) ? OUTPUT_HELICAL_SWEEP : "(none)"}`,
    "gaps.begin",
    ...gaps.map((gap, index) => `gap.${index + 1}=${gap}`),
    "gaps.end",
  ];

  return {
    actions,
    reportLines,
  };
}

function main() {
  ensureFile(DETAIL_FILE);
  const detail = parseDetailFile(DETAIL_FILE);
  const analysis = parseAnalysisFile(ANALYSIS_FILE);
  const output = generateRebuild(detail, analysis);
  fs.writeFileSync(OUTPUT_ACTIONS, `${output.actions.join("\n")}\n`, "utf8");
  fs.writeFileSync(OUTPUT_ACTIONS_DEFAULT, `${output.actions.join("\n")}\n`, "utf8");
  fs.writeFileSync(OUTPUT_REPORT, `${output.reportLines.join("\n")}\n`, "utf8");
  process.stdout.write(`${OUTPUT_ACTIONS}\n${OUTPUT_REPORT}\n`);
}

main();
