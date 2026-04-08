"use strict";

const fs = require("fs");
const path = require("path");
const { QUEUE_DIR } = require("./queue-adapter.js");

const PROFILE_LLM_PIPELINE_VERSION = "2026-04-07-shape-intent-v5";

function getProfileLlmConfig() {
  return {
    style: String(process.env.CREO_PROFILE_LLM_API_STYLE || "responses").trim().toLowerCase(),
    baseUrl: String(process.env.CREO_PROFILE_LLM_BASE_URL || "https://api.openai.com/v1").replace(/\/+$/, ""),
    apiKey: String(process.env.CREO_PROFILE_LLM_API_KEY || process.env.OPENAI_API_KEY || "").trim(),
    model: String(process.env.CREO_PROFILE_LLM_MODEL || "").trim(),
    outputFile: String(process.env.CREO_PROFILE_JSON_OUTPUT || "").trim(),
    maxAttempts: Math.max(1, Number(process.env.CREO_PROFILE_LLM_MAX_ATTEMPTS || 3))
  };
}

function createGeneratedProfilePath(explicitOutputFile) {
  if (explicitOutputFile && String(explicitOutputFile).trim()) {
    return path.resolve(String(explicitOutputFile).trim());
  }
  const timestamp = new Date().toISOString().replace(/[:.]/g, "-");
  return path.join(QUEUE_DIR, `profile.generated.${timestamp}.json`);
}

function buildSystemPrompt() {
  return [
    "You convert natural-language CAD sketch requests into strict JSON only.",
    "Return one JSON object with exactly two top-level keys: shape_contract and profile_json.",
    "Do not output markdown fences, comments, or explanations.",
    "profile_json must follow version brep-2d.v1.",
    "Use units=mm.",
    "Allowed topology for now: one outer loop only, line edges only, no inner loops.",
    "The loop object MUST contain an explicit edge_ids array.",
    "Do not use loop.vertices, loop.points, or loop.edges as substitutes for edge_ids.",
    "profile_json.profile.outer_loop must equal the single loop id.",
    "You MUST satisfy the requested target shape contract exactly.",
    "Do not replace the requested shape with a simpler polygon such as a triangle or rectangle.",
    "If the request is not explicitly for a rectangle, do not output an axis-aligned 4-edge rectangle as a fallback."
  ].join(" ");
}

function buildShapeIntentSystemPrompt() {
  return [
    "You extract shape intent from a natural-language CAD sketch request.",
    "Return JSON only.",
    "Return one object with keys such as family, centered, sides, regular, symmetricX, symmetricY, concave, convex, hasSlot, aspect when applicable.",
    "Do not output profile_json.",
    "Do not collapse the requested shape into a rectangle unless the request explicitly asks for a rectangle."
  ].join(" ");
}

function containsAny(text, patterns) {
  return patterns.some((pattern) => pattern.test(text));
}

function inferPolygonSides(text) {
  const arabicMatch = text.match(/(?:^|[^0-9])([3-9]|10|11|12)\s*[\u8fb9\u908a]\u5f62/);
  if (arabicMatch) {
    return Number(arabicMatch[1]);
  }

  const chineseSides = [
    { re: /\u4e09[\u8fb9\u908a]\u5f62/, sides: 3 },
    { re: /\u56db[\u8fb9\u908a]\u5f62/, sides: 4 },
    { re: /\u4e94[\u8fb9\u908a]\u5f62/, sides: 5 },
    { re: /\u516d[\u8fb9\u908a]\u5f62/, sides: 6 },
    { re: /\u4e03[\u8fb9\u908a]\u5f62/, sides: 7 },
    { re: /\u516b[\u8fb9\u908a]\u5f62/, sides: 8 },
    { re: /\u4e5d[\u8fb9\u908a]\u5f62/, sides: 9 },
    { re: /\u5341[\u8fb9\u908a]\u5f62/, sides: 10 }
  ];

  for (const item of chineseSides) {
    if (item.re.test(text)) {
      return item.sides;
    }
  }
  return 0;
}

function inferShapeIntentFromPrompt(prompt) {
  const text = String(prompt || "").toLowerCase();
  const polygonSides = inferPolygonSides(text);
  const centered = !containsAny(text, [/\boffset\b/, /\u504f\u79fb/, /\u975e\u5c45\u4e2d/, /\bnot centered\b/]);
  const symmetricX = containsAny(text, [/\u5de6\u53f3\u5bf9\u79f0/, /\bx[- ]?symmetric\b/, /\bhorizontal symmetry\b/]);
  const symmetricY = containsAny(text, [/\u4e0a\u4e0b\u5bf9\u79f0/, /\by[- ]?symmetric\b/, /\bvertical symmetry\b/]);
  const concave = containsAny(text, [/\u51f9/, /\u51f9\u69fd/, /\u51f9\u53e3/, /\bconcave\b/, /\bnotch\b/, /\bslot\b/, /\bu[- ]?shape\b/, /\bl[\s_-]*shape\b/]);
  const convex = containsAny(text, [/\u51f8/, /\bconvex\b/]) && !concave;
  const taller = containsAny(text, [/\u9ad8\u4e8e\u5bbd/, /\u7ad6\u5411/, /\btall\b/, /\bvertical\b/]);
  const wider = containsAny(text, [/\u5bbd\u4e8e\u9ad8/, /\u6a2a\u5411/, /\bwide\b/, /\bhorizontal\b/]);
  const hasSlot = containsAny(text, [/\u69fd/, /\u7f3a\u53e3/, /\bslot\b/, /\bnotch\b/, /\bcutout\b/]);
  const polylineLike = containsAny(text, [/\u6298\u7ebf/, /\u6298\u7dda/, /\bpolyline\b/, /\u8f6e\u5ed3/, /\u8f2a\u5ed3/]);
  const glyphLike = containsAny(text, [/[a-z]\s*\u5b57\u5f62/, /[a-z]\s*\u5f62/, /\bletter[- ]?shape\b/, /\bglyph\b/]);

  if (containsAny(text, [/\u4e09\u89d2\u5f62/, /\btriangle\b/]) || polygonSides === 3) {
    return { family: "polygon", sides: 3, regular: true, centered, convex: true };
  }
  if (containsAny(text, [/\u56db[\u8fb9\u908a]\u5f62/, /\u77e9\u5f62/, /\u957f\u65b9\u5f62/, /\u9577\u65b9\u5f62/, /\brectangle\b/, /\brectangular\b/, /\bsquare\b/]) || polygonSides === 4) {
    return { family: "rectangle", sides: 4, regular: false, centered, convex: true, symmetricX: true, symmetricY: true, aspect: taller ? "tall" : (wider ? "wide" : "any") };
  }
  if (containsAny(text, [/\u4e94[\u8fb9\u908a]\u5f62/, /\bpentagon\b/]) || polygonSides === 5) {
    return { family: "polygon", sides: 5, regular: true, centered, convex: true };
  }
  if (containsAny(text, [/\u516d[\u8fb9\u908a]\u5f62/, /\bhexagon\b/]) || polygonSides === 6) {
    return { family: "polygon", sides: 6, regular: true, centered, convex: true };
  }
  if (containsAny(text, [/\u516b[\u8fb9\u908a]\u5f62/, /\boctagon\b/]) || polygonSides === 8) {
    return { family: "polygon", sides: 8, regular: true, centered, convex: true };
  }
  if (containsAny(text, [/\bl\b/, /\bl[\s_-]*shape\b/, /\bl profile\b/, /l\u578b/, /l\u5f62/, /\u4e01\u5b57\u5f62/])) {
    return { family: "l_profile", centered, concave: true, expectedConcaveVertices: 1, hasSlot: false };
  }
  if (polygonSides >= 3) {
    return { family: "polygon", sides: polygonSides, regular: true, centered, convex: !concave };
  }

  return {
    family: "freeform_profile",
    topology: "single_outer_loop_lines_only",
    centered,
    symmetricX,
    symmetricY,
    concave: concave || glyphLike,
    convex,
    hasSlot: hasSlot || glyphLike,
    polylineLike,
    glyphLike,
    aspect: taller ? "tall" : (wider ? "wide" : "any")
  };
}

function buildShapeContractFromIntent(shapeIntent) {
  const centered = shapeIntent && shapeIntent.centered !== false;
  const base = {
    outer_loops: 1,
    edge_kind: "line",
    centered,
    symmetric_x: !!(shapeIntent && shapeIntent.symmetricX),
    symmetric_y: !!(shapeIntent && shapeIntent.symmetricY)
  };

  if (!shapeIntent || typeof shapeIntent !== "object") {
    return { type: "polyline_profile", ...base };
  }
  if (shapeIntent.family === "rectangle") {
    return { type: "rectangle", expected_vertices: 4, expected_edges: 4, ...base };
  }
  if (shapeIntent.family === "l_profile") {
    return { type: "l_profile", expected_vertices: 6, expected_edges: 6, concave: true, expected_concave_vertices: 1, ...base };
  }
  if (shapeIntent.family === "polygon" && Number(shapeIntent.sides) >= 3) {
    return {
      type: "polygon",
      sides: Number(shapeIntent.sides),
      regular: shapeIntent.regular === true,
      expected_vertices: Number(shapeIntent.sides),
      expected_edges: Number(shapeIntent.sides),
      convex: shapeIntent.convex !== false,
      ...base
    };
  }
  return {
    type: "polyline_profile",
    convex: !!shapeIntent.convex,
    concave: !!shapeIntent.concave,
    has_slot: !!shapeIntent.hasSlot,
    forbid_rectangle_fallback: true,
    expected_concave_vertices: Number.isFinite(Number(shapeIntent.expectedConcaveVertices)) ? Number(shapeIntent.expectedConcaveVertices) : undefined,
    aspect: shapeIntent.aspect || "any",
    ...base
  };
}

function mergeShapeIntents(fallbackShapeIntent, llmShapeIntent) {
  const fallback = fallbackShapeIntent || {};
  const generated = llmShapeIntent && typeof llmShapeIntent === "object" ? llmShapeIntent : {};

  const merged = {
    ...generated,
    ...fallback
  };

  const hardFields = [
    "family",
    "sides",
    "regular",
    "centered",
    "concave",
    "convex",
    "hasSlot",
    "expectedConcaveVertices",
    "symmetricX",
    "symmetricY",
    "aspect"
  ];

  for (const key of hardFields) {
    if (fallback[key] !== undefined && fallback[key] !== null && fallback[key] !== "") {
      merged[key] = fallback[key];
    }
  }

  return merged;
}

function buildUserPrompt(prompt, retryFeedback, shapeIntent, targetShapeContract) {
  const parts = [
    "Create a valid shape_contract and profile_json for this 2D sketch request:",
    prompt,
    "Derived shape_intent you must honor:",
    JSON.stringify(shapeIntent),
    "Target shape contract you must satisfy exactly:",
    JSON.stringify(targetShapeContract),
    "profile_json requirements:",
    "- version must be brep-2d.v1",
    "- units must be mm",
    "- vertices/edges/loops/profile are required",
    "- edge kind must be line",
    "- exactly one outer loop",
    "- inner_loops must be empty or omitted",
    "- loops[0] must contain id and edge_ids",
    "- edge_ids must contain explicit edge ids like ['e1','e2','e3']",
    "- do not use vertices or points arrays inside loops",
    "shape_contract requirements:",
    "- include type",
    "- include enough fields to validate the intended shape",
    "- if polygonal, include expected_vertices and expected_edges",
    "- if regular polygon, include sides and regular=true",
    "- if the shape is freeform or concave, do not simplify it into a rectangle",
    "Return JSON shaped like:",
    "{\"shape_contract\": {...}, \"profile_json\": {\"version\": \"brep-2d.v1\", \"units\": \"mm\", \"vertices\": [...], \"edges\": [...], \"loops\": [{\"id\": \"outer\", \"edge_ids\": [\"e1\",\"e2\",\"e3\"]}], \"profile\": {\"outer_loop\": \"outer\", \"inner_loops\": []}}}"
  ];

  if (retryFeedback) {
    parts.push("The previous result was invalid. Fix these exact issues:");
    parts.push(retryFeedback);
  }
  return parts.join("\n");
}

function buildShapeIntentUserPrompt(prompt) {
  return [
    "Extract the intended 2D sketch shape from this request:",
    prompt,
    "Use family values such as polygon, rectangle, l_profile, freeform_profile.",
    "If the request implies a regular N-gon, include sides and regular=true.",
    "If the request implies concavity, symmetry, slot/notch, or aspect ratio, include those fields.",
    "If the request describes a letter-like outline or a polyline outline, mark it as freeform_profile instead of rectangle.",
    "Return JSON only."
  ].join("\n");
}

function summarizeProfileGeometry(profileJson) {
  if (!profileJson || typeof profileJson !== "object") {
    return "profile_json missing";
  }
  const vertices = Array.isArray(profileJson.vertices) ? profileJson.vertices.length : 0;
  const edges = Array.isArray(profileJson.edges) ? profileJson.edges.length : 0;
  const loops = Array.isArray(profileJson.loops) ? profileJson.loops.length : 0;
  let concaveInfo = "";
  try {
    const orderedVertices = getOrderedVertices(profileJson);
    const concaveCount = countConcaveVertices(orderedVertices);
    concaveInfo = `; concave_vertices=${concaveCount}`;
  } catch {
    concaveInfo = "";
  }
  return `actual_profile: vertices=${vertices}; edges=${edges}; loops=${loops}${concaveInfo}`;
}

async function callResponsesApi(config, prompt, retryFeedback, shapeIntent, targetShapeContract) {
  const url = `${config.baseUrl}/responses`;
  const response = await fetch(url, {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      Authorization: `Bearer ${config.apiKey}`
    },
    body: JSON.stringify({
      model: config.model,
      input: [
        {
          role: "system",
          content: [{ type: "input_text", text: buildSystemPrompt() }]
        },
        {
          role: "user",
          content: [{ type: "input_text", text: buildUserPrompt(prompt, retryFeedback, shapeIntent, targetShapeContract) }]
        }
      ]
    })
  });

  const payload = await response.json();
  if (!response.ok) {
    throw new Error(`LLM HTTP ${response.status}: ${JSON.stringify(payload)}`);
  }
  if (typeof payload.output_text === "string" && payload.output_text.trim()) {
    return payload.output_text.trim();
  }

  const textChunks = [];
  for (const item of payload.output || []) {
    for (const content of item.content || []) {
      if (typeof content.text === "string") {
        textChunks.push(content.text);
      }
    }
  }
  if (textChunks.length === 0) {
    throw new Error("LLM returned no text output.");
  }
  return textChunks.join("\n").trim();
}

async function callChatApi(config, prompt, retryFeedback, shapeIntent, targetShapeContract) {
  const url = `${config.baseUrl}/chat/completions`;
  const response = await fetch(url, {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      Authorization: `Bearer ${config.apiKey}`
    },
    body: JSON.stringify({
      model: config.model,
      temperature: 0.1,
      response_format: { type: "json_object" },
      messages: [
        { role: "system", content: buildSystemPrompt() },
        { role: "user", content: buildUserPrompt(prompt, retryFeedback, shapeIntent, targetShapeContract) }
      ]
    })
  });

  const payload = await response.json();
  if (!response.ok) {
    throw new Error(`LLM HTTP ${response.status}: ${JSON.stringify(payload)}`);
  }
  const text = payload?.choices?.[0]?.message?.content;
  if (typeof text !== "string" || !text.trim()) {
    throw new Error("LLM returned no chat content.");
  }
  return text.trim();
}

async function requestShapeIntentWithLlm(config, prompt) {
  const userPrompt = buildShapeIntentUserPrompt(prompt);

  if (config.style === "chat") {
    const url = `${config.baseUrl}/chat/completions`;
    const response = await fetch(url, {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
        Authorization: `Bearer ${config.apiKey}`
      },
      body: JSON.stringify({
        model: config.model,
        temperature: 0.1,
        response_format: { type: "json_object" },
        messages: [
          { role: "system", content: buildShapeIntentSystemPrompt() },
          { role: "user", content: userPrompt }
        ]
      })
    });
    const payload = await response.json();
    if (!response.ok) {
      throw new Error(`LLM HTTP ${response.status}: ${JSON.stringify(payload)}`);
    }
    const text = payload?.choices?.[0]?.message?.content;
    if (typeof text !== "string" || !text.trim()) {
      throw new Error("LLM returned no shape_intent content.");
    }
    return JSON.parse(text);
  }

  const url = `${config.baseUrl}/responses`;
  const response = await fetch(url, {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      Authorization: `Bearer ${config.apiKey}`
    },
    body: JSON.stringify({
      model: config.model,
      input: [
        {
          role: "system",
          content: [{ type: "input_text", text: buildShapeIntentSystemPrompt() }]
        },
        {
          role: "user",
          content: [{ type: "input_text", text: userPrompt }]
        }
      ]
    })
  });
  const payload = await response.json();
  if (!response.ok) {
    throw new Error(`LLM HTTP ${response.status}: ${JSON.stringify(payload)}`);
  }
  const text = typeof payload.output_text === "string" && payload.output_text.trim()
    ? payload.output_text.trim()
    : "";
  if (!text) {
    throw new Error("LLM returned no shape_intent text.");
  }
  return JSON.parse(text);
}

function validateProfileJson(data) {
  if (!data || typeof data !== "object") {
    throw new Error("profile_json is not an object.");
  }
  if (data.version !== "brep-2d.v1") {
    throw new Error(`Unsupported version: ${String(data.version || "")}`);
  }
  if (data.units !== "mm") {
    throw new Error(`Unsupported units: ${String(data.units || "")}`);
  }
  if (!Array.isArray(data.vertices) || data.vertices.length < 3) {
    throw new Error("vertices must contain at least 3 items.");
  }
  if (!Array.isArray(data.edges) || data.edges.length < 3) {
    throw new Error("edges must contain at least 3 items.");
  }
  if (!Array.isArray(data.loops) || data.loops.length !== 1) {
    throw new Error("Current baseline requires exactly one loop.");
  }
  if (!data.profile || typeof data.profile !== "object" || !data.profile.outer_loop) {
    throw new Error("profile.outer_loop is required.");
  }

  const vertexIds = new Set();
  for (const vertex of data.vertices) {
    if (!vertex || typeof vertex.id !== "string" || !vertex.id) {
      throw new Error("Each vertex needs a non-empty id.");
    }
    if (vertexIds.has(vertex.id)) {
      throw new Error(`Duplicate vertex id: ${vertex.id}`);
    }
    if (typeof vertex.x !== "number" || typeof vertex.y !== "number") {
      throw new Error(`Vertex ${vertex.id} requires numeric x/y.`);
    }
    vertexIds.add(vertex.id);
  }

  const edgeIds = new Set();
  for (const edge of data.edges) {
    if (!edge || typeof edge.id !== "string" || !edge.id) {
      throw new Error("Each edge needs a non-empty id.");
    }
    if (edgeIds.has(edge.id)) {
      throw new Error(`Duplicate edge id: ${edge.id}`);
    }
    if (edge.kind !== "line") {
      throw new Error(`Unsupported edge kind: ${String(edge.kind || "")}`);
    }
    if (!vertexIds.has(edge.start) || !vertexIds.has(edge.end)) {
      throw new Error(`Edge ${edge.id} references missing vertices.`);
    }
    edgeIds.add(edge.id);
  }

  const loop = data.loops[0];
  if (!loop || typeof loop.id !== "string" || !Array.isArray(loop.edge_ids) || loop.edge_ids.length < 3) {
    throw new Error("Loop must contain an id and at least 3 edge_ids.");
  }
  for (const edgeId of loop.edge_ids) {
    if (!edgeIds.has(edgeId)) {
      throw new Error(`Loop references missing edge id: ${edgeId}`);
    }
  }
  if (data.profile.outer_loop !== loop.id) {
    throw new Error("profile.outer_loop must reference the single loop id.");
  }
  if (Array.isArray(data.profile.inner_loops) && data.profile.inner_loops.length > 0) {
    throw new Error("Current baseline does not support inner_loops yet.");
  }
}

function validateShapeContract(shapeContract) {
  if (!shapeContract || typeof shapeContract !== "object") {
    throw new Error("shape_contract is required.");
  }
  if (typeof shapeContract.type !== "string" || !shapeContract.type.trim()) {
    throw new Error("shape_contract.type is required.");
  }
}

function getLoopVertexTraversal(profileJson) {
  const edgeMap = new Map(profileJson.edges.map((edge) => [edge.id, edge]));
  const loop = profileJson.loops[0];
  const orderedVertices = [];

  for (const edgeId of loop.edge_ids) {
    const edge = edgeMap.get(edgeId);
    if (!edge) {
      throw new Error(`Missing edge in traversal: ${edgeId}`);
    }
    orderedVertices.push(edge.start);
  }
  return orderedVertices;
}

function distance(a, b) {
  const dx = a.x - b.x;
  const dy = a.y - b.y;
  return Math.sqrt(dx * dx + dy * dy);
}

function validateRegularPolygon(profileJson, shapeContract) {
  const expectedSides = Number(shapeContract.sides || shapeContract.expected_vertices || 0);
  const vertexMap = new Map(profileJson.vertices.map((vertex) => [vertex.id, vertex]));
  const orderedVertices = getLoopVertexTraversal(profileJson).map((id) => vertexMap.get(id)).filter(Boolean);

  if (expectedSides > 0 && profileJson.vertices.length !== expectedSides) {
    throw new Error(`Expected ${expectedSides} vertices but got ${profileJson.vertices.length}.`);
  }
  if (expectedSides > 0 && profileJson.edges.length !== expectedSides) {
    throw new Error(`Expected ${expectedSides} edges but got ${profileJson.edges.length}.`);
  }
  if (orderedVertices.length >= 3 && shapeContract.regular === true) {
    const sideLengths = [];
    for (let i = 0; i < orderedVertices.length; i += 1) {
      sideLengths.push(distance(orderedVertices[i], orderedVertices[(i + 1) % orderedVertices.length]));
    }
    const maxLen = Math.max(...sideLengths);
    const minLen = Math.min(...sideLengths);
    if (maxLen <= 0 || (maxLen - minLen) > Math.max(1e-3, maxLen * 0.05)) {
      throw new Error("Regular polygon contract failed: side lengths are inconsistent.");
    }
  }
}

function validateExpectedCounts(profileJson, shapeContract) {
  if (typeof shapeContract.expected_vertices === "number" && profileJson.vertices.length !== shapeContract.expected_vertices) {
    throw new Error(`Expected ${shapeContract.expected_vertices} vertices but got ${profileJson.vertices.length}.`);
  }
  if (typeof shapeContract.expected_edges === "number" && profileJson.edges.length !== shapeContract.expected_edges) {
    throw new Error(`Expected ${shapeContract.expected_edges} edges but got ${profileJson.edges.length}.`);
  }
  if (typeof shapeContract.outer_loops === "number" && profileJson.loops.length !== shapeContract.outer_loops) {
    throw new Error(`Expected ${shapeContract.outer_loops} loops but got ${profileJson.loops.length}.`);
  }
}

function isAxisAlignedRectangle(profileJson) {
  if (!profileJson || !Array.isArray(profileJson.vertices) || !Array.isArray(profileJson.edges)) {
    return false;
  }
  if (profileJson.vertices.length !== 4 || profileJson.edges.length !== 4) {
    return false;
  }
  const xs = [...new Set(profileJson.vertices.map((vertex) => Number(vertex.x).toFixed(4)))];
  const ys = [...new Set(profileJson.vertices.map((vertex) => Number(vertex.y).toFixed(4)))];
  return xs.length === 2 && ys.length === 2;
}

function getOrderedVertices(profileJson) {
  const vertexMap = new Map(profileJson.vertices.map((vertex) => [vertex.id, vertex]));
  return getLoopVertexTraversal(profileJson).map((id) => vertexMap.get(id)).filter(Boolean);
}

function polygonArea2(vertices) {
  let acc = 0;
  for (let i = 0; i < vertices.length; i += 1) {
    const a = vertices[i];
    const b = vertices[(i + 1) % vertices.length];
    acc += (a.x * b.y) - (b.x * a.y);
  }
  return acc;
}

function countConcaveVertices(vertices) {
  if (vertices.length < 4) {
    return 0;
  }
  const orientation = Math.sign(polygonArea2(vertices)) || 1;
  let concaveCount = 0;
  for (let i = 0; i < vertices.length; i += 1) {
    const prev = vertices[(i - 1 + vertices.length) % vertices.length];
    const curr = vertices[i];
    const next = vertices[(i + 1) % vertices.length];
    const cross = ((curr.x - prev.x) * (next.y - curr.y)) - ((curr.y - prev.y) * (next.x - curr.x));
    if ((Math.sign(cross) || orientation) !== orientation) {
      concaveCount += 1;
    }
  }
  return concaveCount;
}

function validateFreeformCharacteristics(profileJson, shapeContract) {
  const orderedVertices = getOrderedVertices(profileJson);
  const concaveCount = countConcaveVertices(orderedVertices);

  if (shapeContract.concave === true && concaveCount === 0) {
    throw new Error("Expected a concave outline but got a convex loop.");
  }
  if (shapeContract.convex === true && concaveCount > 0) {
    throw new Error(`Expected a convex outline but found ${concaveCount} concave vertices.`);
  }
  if (typeof shapeContract.expected_concave_vertices === "number" &&
      concaveCount !== shapeContract.expected_concave_vertices) {
    throw new Error(`Expected ${shapeContract.expected_concave_vertices} concave vertices but got ${concaveCount}.`);
  }

  const xs = orderedVertices.map((vertex) => vertex.x);
  const ys = orderedVertices.map((vertex) => vertex.y);
  const width = Math.max(...xs) - Math.min(...xs);
  const height = Math.max(...ys) - Math.min(...ys);
  if (shapeContract.aspect === "wide" && !(width > height)) {
    throw new Error(`Expected a wide outline but got width=${width} height=${height}.`);
  }
  if (shapeContract.aspect === "tall" && !(height > width)) {
    throw new Error(`Expected a tall outline but got width=${width} height=${height}.`);
  }
}

function validateSymmetry(profileJson, shapeContract) {
  const tolerance = 1e-3;
  const vertices = profileJson.vertices;
  if (shapeContract.symmetric_x) {
    for (const vertex of vertices) {
      const mirrored = vertices.some((candidate) =>
        Math.abs(candidate.x + vertex.x) <= tolerance &&
        Math.abs(candidate.y - vertex.y) <= tolerance);
      if (!mirrored) {
        throw new Error("Expected left-right symmetry but vertex set is not x-symmetric.");
      }
    }
  }
  if (shapeContract.symmetric_y) {
    for (const vertex of vertices) {
      const mirrored = vertices.some((candidate) =>
        Math.abs(candidate.x - vertex.x) <= tolerance &&
        Math.abs(candidate.y + vertex.y) <= tolerance);
      if (!mirrored) {
        throw new Error("Expected up-down symmetry but vertex set is not y-symmetric.");
      }
    }
  }
}

function validateShapeContractAgainstProfile(shapeContract, profileJson) {
  validateShapeContract(shapeContract);
  validateExpectedCounts(profileJson, shapeContract);

  if (shapeContract.edge_kind && shapeContract.edge_kind !== "line") {
    throw new Error(`Unsupported shape_contract.edge_kind: ${shapeContract.edge_kind}`);
  }

  if (shapeContract.type === "polygon" && (shapeContract.sides || shapeContract.regular === true)) {
    validateRegularPolygon(profileJson, shapeContract);
    validateSymmetry(profileJson, shapeContract);
    return;
  }

  if ((shapeContract.type !== "rectangle" || shapeContract.forbid_rectangle_fallback === true) && isAxisAlignedRectangle(profileJson)) {
    throw new Error("Generated profile collapsed to a rectangle fallback, which does not satisfy the requested freeform intent.");
  }

  validateFreeformCharacteristics(profileJson, shapeContract);
  validateSymmetry(profileJson, shapeContract);
}

function mergeShapeContracts(baseContract, generatedContract) {
  return {
    ...(generatedContract || {}),
    ...(baseContract || {}),
    type: (baseContract && baseContract.type) || (generatedContract && generatedContract.type) || ""
  };
}

function normalizeLoopEdgeIds(loop, edges, vertices) {
  if (!loop || typeof loop !== "object") {
    return;
  }
  if (Array.isArray(loop.edge_ids) && loop.edge_ids.length > 0) {
    return;
  }
  if (Array.isArray(loop.edges) && loop.edges.every((item) => typeof item === "string")) {
    loop.edge_ids = [...loop.edges];
    return;
  }

  if (Array.isArray(loop.vertices) && loop.vertices.length >= 3) {
    const edgeByPair = new Map();
    for (const edge of edges || []) {
      if (edge && typeof edge.id === "string" && typeof edge.start === "string" && typeof edge.end === "string") {
        edgeByPair.set(`${edge.start}->${edge.end}`, edge.id);
      }
    }

    const edgeIds = [];
    for (let i = 0; i < loop.vertices.length; i += 1) {
      const start = loop.vertices[i];
      const end = loop.vertices[(i + 1) % loop.vertices.length];
      const direct = edgeByPair.get(`${start}->${end}`);
      const reverse = edgeByPair.get(`${end}->${start}`);
      if (typeof direct === "string") {
        edgeIds.push(direct);
      } else if (typeof reverse === "string") {
        edgeIds.push(reverse);
      } else {
        edgeIds.length = 0;
        break;
      }
    }
    if (edgeIds.length >= 3) {
      loop.edge_ids = edgeIds;
      return;
    }
  }

  if ((!Array.isArray(loop.edge_ids) || loop.edge_ids.length === 0) &&
      Array.isArray(edges) &&
      Array.isArray(vertices) &&
      edges.length >= 3 &&
      vertices.length === edges.length) {
    loop.edge_ids = edges.map((edge) => edge.id).filter((id) => typeof id === "string" && id);
  }
}

function normalizeGeneratedEnvelopeData(data) {
  if (!data || typeof data !== "object") {
    return data;
  }

  if (!data.profile_json &&
      data.version === "brep-2d.v1" &&
      Array.isArray(data.vertices) &&
      Array.isArray(data.edges) &&
      Array.isArray(data.loops)) {
    data = {
      shape_contract: data.shape_contract || {},
      profile_json: {
        version: data.version,
        units: data.units,
        vertices: data.vertices,
        edges: data.edges,
        loops: data.loops,
        profile: data.profile || {}
      }
    };
  }

  if (data.profile_json && typeof data.profile_json === "object") {
    const profileJson = data.profile_json;
    if (!profileJson.profile || typeof profileJson.profile !== "object") {
      profileJson.profile = {};
    }
    if (!Array.isArray(profileJson.loops)) {
      profileJson.loops = [];
    }
    if (profileJson.loops.length === 1) {
      const loop = profileJson.loops[0];
      normalizeLoopEdgeIds(loop, profileJson.edges, profileJson.vertices);
      if (!profileJson.profile.outer_loop && loop && typeof loop.id === "string" && loop.id) {
        profileJson.profile.outer_loop = loop.id;
      }
      if (!Array.isArray(profileJson.profile.inner_loops)) {
        profileJson.profile.inner_loops = [];
      }
    }
  }

  return data;
}

function parseGeneratedEnvelope(rawText) {
  let data;
  try {
    data = JSON.parse(rawText);
  } catch (error) {
    throw new Error(`LLM did not return valid JSON: ${error.message}`);
  }

  if (!data || typeof data !== "object") {
    throw new Error("LLM JSON envelope is invalid.");
  }
  data = normalizeGeneratedEnvelopeData(data);
  if (!data.shape_contract) {
    throw new Error("Missing shape_contract.");
  }
  if (!data.profile_json) {
    throw new Error("Missing profile_json.");
  }

  validateProfileJson(data.profile_json);
  validateShapeContract(data.shape_contract);
  return data;
}

async function requestEnvelope(config, prompt, retryFeedback, shapeIntent, targetShapeContract) {
  return config.style === "chat"
    ? callChatApi(config, prompt, retryFeedback, shapeIntent, targetShapeContract)
    : callResponsesApi(config, prompt, retryFeedback, shapeIntent, targetShapeContract);
}

async function generateProfileJsonFromPrompt(prompt, outputFile) {
  const config = getProfileLlmConfig();
  const fallbackShapeIntent = inferShapeIntentFromPrompt(prompt);
  const finalOutputFile = createGeneratedProfilePath(outputFile || config.outputFile);

  if (!config.apiKey) {
    throw new Error("Missing CREO_PROFILE_LLM_API_KEY or OPENAI_API_KEY.");
  }
  if (!config.model) {
    throw new Error("Missing CREO_PROFILE_LLM_MODEL.");
  }

  let lastError = null;
  let retryFeedback = "";

  for (let attempt = 1; attempt <= config.maxAttempts; attempt += 1) {
    try {
      const llmShapeIntent = await requestShapeIntentWithLlm(config, prompt);
      const shapeIntent = mergeShapeIntents(fallbackShapeIntent, llmShapeIntent);
      const targetShapeContract = buildShapeContractFromIntent(shapeIntent);
      const rawText = await requestEnvelope(config, prompt, retryFeedback, shapeIntent, targetShapeContract);
      const envelope = parseGeneratedEnvelope(rawText);
      envelope.shape_contract = mergeShapeContracts(targetShapeContract, envelope.shape_contract);
      try {
        validateShapeContractAgainstProfile(envelope.shape_contract, envelope.profile_json);
      } catch (validationError) {
        validationError.rawProfileJson = envelope.profile_json;
        throw validationError;
      }
      fs.mkdirSync(path.dirname(finalOutputFile), { recursive: true });
      fs.writeFileSync(finalOutputFile, `${JSON.stringify(envelope.profile_json, null, 2)}\n`, "utf8");

      return {
        pipelineVersion: PROFILE_LLM_PIPELINE_VERSION,
        provider: {
          style: config.style,
          baseUrl: config.baseUrl,
          model: config.model
        },
        attemptsUsed: attempt,
        outputFile: finalOutputFile,
        shapeIntent,
        effectiveShapeContract: envelope.shape_contract,
        shapeContract: envelope.shape_contract,
        profile: envelope.profile_json
      };
    } catch (error) {
      lastError = error;
      retryFeedback = String(error && error.message ? error.message : error);
      if (typeof error?.rawProfileJson === "object") {
        retryFeedback = `${retryFeedback}\n${summarizeProfileGeometry(error.rawProfileJson)}`;
      }
    }
  }

  throw new Error(`Profile generation failed after ${config.maxAttempts} attempts: ${lastError ? lastError.message : "unknown error"}`);
}

module.exports = {
  PROFILE_LLM_PIPELINE_VERSION,
  getProfileLlmConfig,
  generateProfileJsonFromPrompt
};
