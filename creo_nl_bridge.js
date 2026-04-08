#!/usr/bin/env node

const fs = require("fs");
const path = require("path");

const DEFAULT_OUTPUT = path.join(process.cwd(), "creo_output");
const MAPKEYS_PATH = path.join(process.cwd(), "creo_mapkeys.json");
const CREOJS_DIR = "D:\\PTC\\Creo10M050\\Creo 10.0.5.0\\Common Files\\apps\\creojs\\creojsweb";

function parseArgs(argv) {
  const args = { prompt: "", outDir: DEFAULT_OUTPUT };
  for (let index = 2; index < argv.length; index += 1) {
    const current = argv[index];
    if (current === "--prompt" || current === "-p") {
      args.prompt = argv[index + 1] || "";
      index += 1;
    } else if (current === "--out" || current === "-o") {
      args.outDir = path.resolve(argv[index + 1] || DEFAULT_OUTPUT);
      index += 1;
    }
  }
  return args;
}

function slugifyName(input, fallback) {
  const ascii = (input || "")
    .toLowerCase()
    .replace(/[^a-z0-9_]+/g, "_")
    .replace(/^_+|_+$/g, "")
    .slice(0, 31);
  return ascii || fallback;
}

function parseNumber(text, patterns) {
  for (const pattern of patterns) {
    const match = text.match(pattern);
    if (match) {
      return Number(match[1]);
    }
  }
  return null;
}

function parseCuboid(text) {
  const compact = text.replace(/\s+/g, "");
  const byMultiply = compact.match(/(\d+(?:\.\d+)?)\s*[xX*]\s*(\d+(?:\.\d+)?)\s*[xX*]\s*(\d+(?:\.\d+)?)/);
  if (!byMultiply) {
    return null;
  }

  if (!/(长方体|方块|块体|矩形块|矩形体|盒体|block|cuboid|box)/i.test(text)) {
    return null;
  }

  return {
    shape: "block",
    width: Number(byMultiply[1]),
    depth: Number(byMultiply[2]),
    height: Number(byMultiply[3]),
  };
}

function parseCylinder(text) {
  if (!/(圆柱|柱体|圆棒|cylinder)/i.test(text)) {
    return null;
  }

  const diameter = parseNumber(text, [
    /直径\s*(\d+(?:\.\d+)?)/,
    /diameter\s*(\d+(?:\.\d+)?)/i,
    /phi\s*(\d+(?:\.\d+)?)/i,
    /d\s*=\s*(\d+(?:\.\d+)?)/i,
  ]);

  const height = parseNumber(text, [
    /高度\s*(\d+(?:\.\d+)?)/,
    /长度\s*(\d+(?:\.\d+)?)/,
    /高\s*(\d+(?:\.\d+)?)/,
    /height\s*(\d+(?:\.\d+)?)/i,
    /length\s*(\d+(?:\.\d+)?)/i,
  ]);

  if (diameter == null || height == null) {
    return null;
  }

  return {
    shape: "cylinder",
    diameter,
    height,
  };
}

function inferPartName(text) {
  const named = text.match(/(?:名字|名称|命名为|叫做|name(?:d)?(?:\s+it)?\s+)([A-Za-z0-9_\-]+)/i);
  if (named) {
    return slugifyName(named[1], "nl_part");
  }
  if (/(圆柱|柱体|圆棒|cylinder)/i.test(text)) {
    return "cylinder_part";
  }
  if (/(长方体|方块|块体|矩形块|矩形体|盒体|block|cuboid|box)/i.test(text)) {
    return "block_part";
  }
  return "nl_part";
}

function parsePrompt(prompt) {
  const partName = inferPartName(prompt);
  const shapeRequest = parseCuboid(prompt) || parseCylinder(prompt) || {
    shape: "block",
    width: 100,
    depth: 50,
    height: 20,
  };

  return {
    sourcePrompt: prompt,
    partName,
    units: "mm",
    workflow: "template_dimensions",
    shapeRequest,
    limitations: [
      "CreoJS CreateFeature is documented but marked 'Not implemented in the current release'.",
      "This workflow uses documented dimension and parameter APIs to drive an existing Creo-native template feature.",
      "You need a template part open in Creo before applying dimensions.",
    ],
  };
}

function defaultConfig() {
  return {
    metadata: {
      description: "Configuration for local Creo automation experiments.",
      note: "Template bindings are the recommended path for parameterized modeling because CreateFeature is not implemented in CreoJS.",
    },
    macros: {
      new_part: {
        description: "Create a new solid part using the default template.",
        template: "~ Command `ProCmdModelNew`;\n~ Activate `new` `OK`",
        automationLevel: "automatic",
      },
      extrude_rectangle: {
        description: "Legacy cfx macro flow kept as a fallback.",
        commandKey: "ProCmdFtExtrude",
        template:
          "~ Activate `main_dlg_cur` `page_Model_control_btn` 1;\n" +
          "~ Command `ProCmdFtExtrude` ;\n" +
          "~ Select `main_dlg_cur` `PHTLeft.AssyTree` 1 `T3 2`;\n" +
          "~ Command `ProCmdSketRectangle`  1;\n" +
          "~ LButtonArm `main_dlg_cur` `proe_win` 9 480 434 0 1 1618 924 1920 1200 776560;\n" +
          "~ LButtonDisarm `main_dlg_cur` `proe_win` 9 480 434 0 0 1618 924 1920 1200 776650;\n" +
          "~ LButtonArm `main_dlg_cur` `proe_win` 9 558 474 0 1 1618 924 1920 1200 777064;\n" +
          "~ LButtonDisarm `main_dlg_cur` `proe_win` 9 558 474 0 0 1618 896 1920 1200 777475;\n" +
          "~ Command `ProCmdSketDone` ;\n" +
          "~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;\n" +
          "~ Activate `main_dlg_cur` `mod_dim_emb`;\n" +
          "~ Activate `main_dlg_cur` `dashInst0.Done`;",
        automationLevel: "partial",
        mapkeyName: "cfx",
      },
    },
    commandMacroMap: {},
    templateBindings: {
      block: {
        description: "Bind an existing block extrude feature to width/depth/height dimensions.",
        featureId: "",
        featureName: "",
        dimensions: {
          width: "",
          depth: "",
          height: "",
        },
      },
      cylinder: {
        description: "Bind an existing cylinder extrude/revolve feature to diameter/height dimensions.",
        featureId: "",
        featureName: "",
        dimensions: {
          diameter: "",
          height: "",
        },
      },
    },
  };
}

function ensureConfigFile() {
  const defaults = defaultConfig();
  if (!fs.existsSync(MAPKEYS_PATH)) {
    fs.writeFileSync(MAPKEYS_PATH, JSON.stringify(defaults, null, 2), "utf8");
  }

  const current = JSON.parse(fs.readFileSync(MAPKEYS_PATH, "utf8"));
  const currentMacros = current.macros || {};
  const mergedMacros = {};
  const macroKeys = new Set([
    ...Object.keys(defaults.macros || {}),
    ...Object.keys(currentMacros),
  ]);
  macroKeys.forEach((key) => {
    mergedMacros[key] = {
      ...((defaults.macros && defaults.macros[key]) || {}),
      ...(currentMacros[key] || {}),
    };
  });

  const merged = {
    ...defaults,
    ...current,
    macros: mergedMacros,
    commandMacroMap: {
      ...defaults.commandMacroMap,
      ...(current.commandMacroMap || {}),
    },
    templateBindings: {
      ...defaults.templateBindings,
      ...(current.templateBindings || {}),
    },
  };

  fs.writeFileSync(MAPKEYS_PATH, JSON.stringify(merged, null, 2), "utf8");
  return merged;
}

function buildExecutionPlan(intent, config) {
  const shape = intent.shapeRequest.shape;
  const binding = config.templateBindings[shape] || {};

  return [
    {
      type: "template_dimensions",
      shape,
      targetFeatureId: binding.featureId || "",
      targetFeatureName: binding.featureName || "",
      requestedDimensions: { ...intent.shapeRequest },
      dimensionBindings: binding.dimensions || {},
      workflow: "Inspect active model, then write documented dimension values back to the bound feature.",
      apiCalls: [
        "model.ListFeaturesByType(true)",
        "feature.ListSubItems(pfcModelItemType.ITEM_DIMENSION)",
        "dimension.DimValue = newValue",
        "model.Regenerate()",
      ],
      macroFallback: config.macros.extrude_rectangle?.mapkeyName || "",
    },
    {
      type: "template_learning",
      shape,
      targetFeatureId: binding.featureId || "",
      targetFeatureName: binding.featureName || "",
      outputs: ["learned_template.json", "semanticBindings"],
      workflow: "Read a sample Creo feature and package it as a reusable natural-language template.",
    },
    {
      type: "model_tree_command_recognition",
      shape,
      outputs: ["model_tree_commands.json"],
      workflow: "Identify command candidates for every model-tree feature using feature type/subtype rules.",
      outputFields: [
        "featureId",
        "featureName",
        "featureType",
        "featureSubType",
        "primaryCommand",
        "commandCandidates",
      ],
    },
    {
      type: "forward_rebuild_flow",
      shape,
      outputs: ["model_rebuild_flow.json"],
      workflow: "Convert recognized model-tree features into an ordered forward command flow for model regeneration.",
      outputFields: [
        "step",
        "command",
        "featureRef",
        "parameters",
        "replayStatus",
      ],
    },
    {
      type: "rebuild_flow_execution",
      shape,
      outputs: ["model_rebuild_execution.json", "new_model_in_creo"],
      workflow: "Create a blank part by macro, replay feature macros by command stream, then regenerate and save.",
      apiCalls: [
        "session.RunMacro(new_part_macro)",
        "session.RunMacro(feature_macro)",
        "model.ListFeaturesByType(true)",
        "dimension.DimValue = newValue",
        "model.Regenerate()",
        "model.Save()",
      ],
    },
  ];
}

function toFileUrl(localPath) {
  return `file:///${localPath.replace(/\\/g, "/")}`;
}

function buildRunnerHtml(intent, executionPlan, config) {
  const payload = JSON.stringify({ intent, executionPlan, config }, null, 2);
  const creoJsUrl = toFileUrl(path.join(CREOJS_DIR, "creojs.js"));
  const browserBridgeUrl = toFileUrl(path.join(CREOJS_DIR, "browser.creojs"));

  return `<!doctype html>
<html lang="zh-CN">
  <head>
    <meta charset="utf-8">
    <title>Creo Parametric Driver</title>
    <script src="${creoJsUrl}"></script>
    <script type="text/creojs" src="${browserBridgeUrl}"></script>
    <script type="text/creojs">
      var codexLastFeatureReadMethod = "unknown";
      var codexLastFeatureReadLog = [];

      function codexToArray(seq) {
        if (!seq) return [];
        if (Array.isArray(seq)) return seq;
        if (typeof seq.forEach === "function") {
          var arr = [];
          seq.forEach(function (item) { arr.push(item); });
          return arr;
        }
        if (typeof seq.length === "number") {
          var arrByLength = [];
          for (var i = 0; i < seq.length; i += 1) arrByLength.push(seq[i]);
          return arrByLength;
        }
        if (typeof seq.Count === "number" && typeof seq.Item === "function") {
          var arrByCount = [];
          for (var j = 0; j < seq.Count; j += 1) arrByCount.push(seq.Item(j));
          return arrByCount;
        }
        return [];
      }

      function codexListFeatureDimensions(feature) {
        var dims = [];
        if (!feature) {
          return dims;
        }

        var dimItems = codexToArray(feature.ListSubItems(pfcModelItemType.ITEM_DIMENSION));
        dimItems.forEach(function (dim) {
          dims.push({
            id: dim.Id,
            symbol: dim.Symbol,
            value: dim.DimValue
          });
        });
        return dims;
      }

      function codexGetFeatureObjects(model) {
        var features = null;
        codexLastFeatureReadMethod = "unknown";
        codexLastFeatureReadLog = [];

        try {
          features = codexToArray(model.ListFeaturesByType(true));
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(true)", ok: true, count: features ? features.length : 0 });
          if (features && features.length > 0) {
            codexLastFeatureReadMethod = "ListFeaturesByType(true)";
            return features;
          }
        } catch (ex1) {
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(true)", ok: false, error: String(ex1) });
        }

        try {
          features = codexToArray(model.ListFeaturesByType(true, null));
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(true,null)", ok: true, count: features ? features.length : 0 });
          if (features && features.length > 0) {
            codexLastFeatureReadMethod = "ListFeaturesByType(true,null)";
            return features;
          }
        } catch (ex2) {
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(true,null)", ok: false, error: String(ex2) });
        }

        try {
          features = codexToArray(model.ListFeaturesByType(false));
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(false)", ok: true, count: features ? features.length : 0 });
          if (features && features.length > 0) {
            codexLastFeatureReadMethod = "ListFeaturesByType(false)";
            return features;
          }
        } catch (ex3) {
          codexLastFeatureReadLog.push({ method: "ListFeaturesByType(false)", ok: false, error: String(ex3) });
        }

        try {
          if (typeof pfcGetScript === "function") {
            var script = pfcGetScript();
            var result = script.pwlMdlFeaturesGet(model.FileName);
            features = result && result.FeatureObjects ? codexToArray(result.FeatureObjects) : null;
            codexLastFeatureReadLog.push({ method: "pwlMdlFeaturesGet", ok: true, count: features ? features.length : 0 });
            if (features && features.length > 0) {
              codexLastFeatureReadMethod = "pwlMdlFeaturesGet";
              return features;
            }
          } else {
            codexLastFeatureReadLog.push({ method: "pwlMdlFeaturesGet", ok: false, error: "pfcGetScript unavailable" });
          }
        } catch (ex4) {
          codexLastFeatureReadLog.push({ method: "pwlMdlFeaturesGet", ok: false, error: String(ex4) });
        }

        try {
          if (typeof model.ListItems === "function") {
            features = codexToArray(model.ListItems(pfcModelItemType.ITEM_FEATURE));
            codexLastFeatureReadLog.push({ method: "ListItems(ITEM_FEATURE)", ok: true, count: features ? features.length : 0 });
            if (features && features.length > 0) {
              codexLastFeatureReadMethod = "ListItems(ITEM_FEATURE)";
              return features;
            }
          } else {
            codexLastFeatureReadLog.push({ method: "ListItems(ITEM_FEATURE)", ok: false, error: "ListItems unavailable" });
          }
        } catch (ex5) {
          codexLastFeatureReadLog.push({ method: "ListItems(ITEM_FEATURE)", ok: false, error: String(ex5) });
        }

        codexLastFeatureReadMethod = "none";
        return [];
      }

      function codexGetFeatureById(model, featureId) {
        try {
          if (typeof model.GetFeatureById === "function") {
            var direct = model.GetFeatureById(featureId);
            if (direct) return direct;
          }
        } catch (ignore1) {}

        var allFeatures = codexGetFeatureObjects(model) || [];
        for (var i = 0; i < allFeatures.length; i += 1) {
          var current = allFeatures[i];
          if (current && Number(current.Id) === Number(featureId)) {
            return current;
          }
        }
        return null;
      }

      function codexGetActiveModelInfo() {
        var session = pfcGetCurrentSession();
        var model = codexGetWorkingModel(session);
        if (!model) {
          return null;
        }
        return {
          fileName: model.FileName,
          fullName: model.FullName || model.FileName
        };
      }

      function codexGetWorkingModel(session) {
        var s = session || pfcGetCurrentSession();
        var model = null;

        try {
          if (typeof s.GetCurrentWindow === "function") {
            var winA = s.GetCurrentWindow();
            if (winA) {
              if (typeof winA.GetModel === "function") model = winA.GetModel();
              if (!model && winA.Model) model = winA.Model;
            }
          }
        } catch (ignore1) {}

        try {
          if (!model && s.CurrentWindow) {
            var winB = s.CurrentWindow;
            if (winB) {
              if (typeof winB.GetModel === "function") model = winB.GetModel();
              if (!model && winB.Model) model = winB.Model;
            }
          }
        } catch (ignore2) {}

        try {
          if (!model && typeof s.GetActiveModel === "function") {
            model = s.GetActiveModel();
          }
        } catch (ignore3) {}

        return model;
      }

      function codexRunMacro(command) {
        pfcGetCurrentSession().RunMacro(command);
      }

      function codexNormalizeModelBaseName(rawName, sourceModel) {
        var sourceSeed = "";
        if (sourceModel && sourceModel.FileName) {
          sourceSeed = String(sourceModel.FileName || "").toLowerCase().replace(/\\.[^.]+$/, "");
        }
        var fallback = sourceSeed ? (sourceSeed + "_rebuilt") : "nl_rebuilt";
        var name = String(rawName || "").toLowerCase().replace(/\\.[^.]+$/, "");
        name = name.replace(/[^a-z0-9_]+/g, "_").replace(/^_+|_+$/g, "");
        if (!name) name = fallback;
        if (/^[0-9]/.test(name)) name = "p_" + name;
        if (name.length > 31) name = name.substring(0, 31);
        if (!name) name = "nl_rebuilt";
        return name;
      }

      function codexBuildModelNameCandidates(baseName, maxCount) {
        var out = [];
        var limit = Number(maxCount || 20);
        for (var i = 0; i < limit; i += 1) {
          var suffix = i === 0 ? "" : ("_" + (i + 1));
          var headLimit = Math.max(1, 31 - suffix.length);
          var trimmed = String(baseName || "nl_rebuilt").substring(0, headLimit);
          out.push(trimmed + suffix);
        }
        return out;
      }

      function codexTryCopyAndRetrieveModel(sourceModel, requestedName) {
        var baseName = codexNormalizeModelBaseName(requestedName, sourceModel);
        var nameCandidates = codexBuildModelNameCandidates(baseName, 24);
        var attempts = [];

        if (!sourceModel || typeof sourceModel.CopyAndRetrieve !== "function") {
          return {
            ok: false,
            error: "CopyAndRetrieve is unavailable in this CreoJS runtime.",
            requestedBase: baseName,
            attempts: attempts
          };
        }

        for (var i = 0; i < nameCandidates.length; i += 1) {
          var candidate = nameCandidates[i];
          try {
            var copied = sourceModel.CopyAndRetrieve(candidate);
            if (copied) {
              attempts.push({ name: candidate, ok: true, method: "CopyAndRetrieve" });
              return {
                ok: true,
                method: "CopyAndRetrieve",
                usedName: candidate,
                model: copied,
                attempts: attempts
              };
            }
            attempts.push({ name: candidate, ok: false, error: "CopyAndRetrieve returned null" });
          } catch (copyEx) {
            attempts.push({ name: candidate, ok: false, error: String(copyEx) });
          }
        }

        return {
          ok: false,
          error: "CopyAndRetrieve failed for all candidate names.",
          requestedBase: baseName,
          attempts: attempts
        };
      }

      function codexActivateModelWindow(session, model) {
        var result = { modelDisplay: "not_run", createModelWindow: "not_run", activate: "not_run" };
        try {
          model.Display();
          result.modelDisplay = "ok";
        } catch (displayEx) {
          result.modelDisplay = String(displayEx);
        }

        try {
          var win = session.CreateModelWindow(model);
          result.createModelWindow = "ok";
          if (win && typeof win.Activate === "function") {
            win.Activate();
            result.activate = "ok";
          } else {
            result.activate = "window_has_no_activate";
          }
        } catch (winEx) {
          result.createModelWindow = String(winEx);
        }
        return result;
      }

      function codexNormalizeDimensionMap(rawMap) {
        var out = {};
        Object.keys(rawMap || {}).forEach(function (symbol) {
          var key = String(symbol || "").toLowerCase();
          var val = Number(rawMap[symbol]);
          if (key && !Number.isNaN(val)) {
            out[key] = val;
          }
        });
        return out;
      }

      function codexMergeDimensionMaps(baseMap, overrideMap) {
        var merged = {};
        var baseNorm = codexNormalizeDimensionMap(baseMap || {});
        var overrideNorm = codexNormalizeDimensionMap(overrideMap || {});

        Object.keys(baseNorm).forEach(function (key) {
          merged[key] = baseNorm[key];
        });
        Object.keys(overrideNorm).forEach(function (key) {
          merged[key] = overrideNorm[key];
        });
        return merged;
      }

      function codexApplyDimensionMapToFeature(feature, dimensionMap) {
        var normalized = codexNormalizeDimensionMap(dimensionMap || {});
        var dimItems = codexToArray(feature.ListSubItems(pfcModelItemType.ITEM_DIMENSION));
        var touched = {};
        var updates = [];
        var missingSymbols = [];

        dimItems.forEach(function (dim) {
          var symbol = String(dim.Symbol || "");
          var symbolKey = symbol.toLowerCase();
          if (!normalized.hasOwnProperty(symbolKey)) {
            return;
          }
          touched[symbolKey] = true;
          try {
            dim.DimValue = normalized[symbolKey];
            updates.push({
              symbol: symbol,
              dimensionId: dim.Id,
              value: normalized[symbolKey],
              status: "assigned"
            });
          } catch (assignEx) {
            updates.push({
              symbol: symbol,
              dimensionId: dim.Id,
              value: normalized[symbolKey],
              status: "error",
              errorString: String(assignEx)
            });
          }
        });

        Object.keys(normalized).forEach(function (key) {
          if (!touched[key]) {
            missingSymbols.push(key);
          }
        });

        return {
          requestedSymbolCount: Object.keys(normalized).length,
          assignedCount: updates.filter(function (u) { return u.status === "assigned"; }).length,
          updates: updates,
          missingSymbols: missingSymbols
        };
      }

      function codexApplyDimensionMapToFeatureByOrder(feature, dimensionMap) {
        var normalized = codexNormalizeDimensionMap(dimensionMap || {});
        var keys = Object.keys(normalized);
        var dimItems = codexToArray(feature.ListSubItems(pfcModelItemType.ITEM_DIMENSION));
        var updates = [];
        var maxCount = keys.length < dimItems.length ? keys.length : dimItems.length;

        for (var i = 0; i < maxCount; i += 1) {
          var key = keys[i];
          var dim = dimItems[i];
          try {
            dim.DimValue = normalized[key];
            updates.push({
              symbol: dim.Symbol,
              dimensionId: dim.Id,
              sourceKey: key,
              value: normalized[key],
              status: "assigned_by_order"
            });
          } catch (assignEx) {
            updates.push({
              symbol: dim.Symbol,
              dimensionId: dim.Id,
              sourceKey: key,
              value: normalized[key],
              status: "error",
              errorString: String(assignEx)
            });
          }
        }

        return {
          requestedSymbolCount: keys.length,
          assignedCount: updates.filter(function (u) { return u.status === "assigned_by_order"; }).length,
          updates: updates,
          missingSymbols: keys.slice(maxCount),
          usedOrderFallback: true
        };
      }

      function codexCaptureFeatureIdMap(model) {
        var out = {};
        var features = codexGetFeatureObjects(model) || [];
        features.forEach(function (f) {
          if (!f) return;
          var id = Number(f.Id);
          if (!Number.isNaN(id) && id > 0) {
            out[String(id)] = true;
          }
        });
        return out;
      }

      function codexGetMaxFeatureId(model) {
        var maxId = 0;
        var features = codexGetFeatureObjects(model) || [];
        features.forEach(function (f) {
          if (!f) return;
          var id = Number(f.Id);
          if (!Number.isNaN(id) && id > maxId) maxId = id;
        });
        return maxId;
      }

      function codexFindNewFeatures(model, oldFeatureIds) {
        var out = [];
        var features = codexGetFeatureObjects(model) || [];
        features.forEach(function (f) {
          if (!f) return;
          var id = Number(f.Id);
          if (Number.isNaN(id) || id <= 0) return;
          if (!oldFeatureIds || !oldFeatureIds[String(id)]) {
            out.push(f);
          }
        });
        out.sort(function (a, b) { return Number(a.Id) - Number(b.Id); });
        return out;
      }

      function codexRenderMacroTemplate(template, vars) {
        return String(template || "").replace(/\{([^{}]+)\}/g, function (_all, tokenName) {
          var key = String(tokenName || "").trim().toLowerCase();
          if (vars && Object.prototype.hasOwnProperty.call(vars, key)) {
            return String(vars[key]);
          }
          return _all;
        });
      }

      function codexResolveMacroCommandText(spec, vars) {
        if (!spec) return "";
        if (typeof spec === "string") {
          return codexRenderMacroTemplate(spec, vars);
        }

        if (spec.mapkeyName) {
          return "%" + String(spec.mapkeyName) + ";";
        }

        if (spec.template) {
          return codexRenderMacroTemplate(spec.template, vars);
        }

        return "";
      }

      function codexResolveStepMacroSpec(step, commandMacroMap) {
        var map = commandMacroMap || {};
        var candidates = [];

        if (step && step.command) candidates.push(step.command);
        if (step && step.commandCandidates && step.commandCandidates.length) {
          step.commandCandidates.forEach(function (c) {
            if (candidates.indexOf(c) < 0) candidates.push(c);
          });
        }

        for (var i = 0; i < candidates.length; i += 1) {
          var cmd = candidates[i];
          if (map && Object.prototype.hasOwnProperty.call(map, cmd) && map[cmd]) {
            return { command: cmd, spec: map[cmd] };
          }
        }

        return null;
      }

      function codexBuildMacroVars(request, step, dimMap) {
        var vars = {};
        var modelName = request && request.newModelName ? String(request.newModelName) : "";
        vars.new_model_name = modelName;
        vars.model_name = modelName;

        if (step && step.featureRef) {
          vars.feature_id = String(step.featureRef.featureId || "");
          vars.feature_name = String(step.featureRef.featureName || "");
        }

        Object.keys(dimMap || {}).forEach(function (k) {
          var key = String(k || "");
          var keyLower = key.toLowerCase();
          vars[keyLower] = dimMap[k];
          vars["dim:" + keyLower] = dimMap[k];
        });

        var logicalDimensions = request && request.logicalDimensions ? request.logicalDimensions : {};
        Object.keys(logicalDimensions || {}).forEach(function (k) {
          var key = String(k || "").toLowerCase();
          var val = Number(logicalDimensions[k]);
          if (!Number.isNaN(val)) {
            vars[key] = val;
          }
        });

        return vars;
      }

      function codexPickPrimaryDimensionValue(dimMap) {
        var normalized = codexNormalizeDimensionMap(dimMap || {});
        var keys = Object.keys(normalized);
        if (keys.length === 0) return 10;
        return normalized[keys[0]];
      }

      function codexBuildMacroFromCommandSequence(commandSequence, dimMap) {
        var seq = codexToArray(commandSequence || []);
        if (!seq || seq.length === 0) return "";
        var lines = [];
        var primaryDim = codexPickPrimaryDimensionValue(dimMap);
        var hasExtrude = false;

        seq.forEach(function (cmdName) {
          var cmd = String(cmdName || "").trim();
          if (!cmd) return;
          if (cmd === "ProCmdFtExtrude") hasExtrude = true;
          lines.push("~ Command \`" + cmd + "\`;");
        });

        if (hasExtrude) {
          lines.push("~ Command \`ProCmdSketDone\`;");
          lines.push("~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`" + String(primaryDim) + "\`;");
          lines.push("~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;");
        }
        lines.push("~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;");
        return lines.join("\\n");
      }

      function codexNormalizeLearnedMacroTemplate(templateText) {
        var lines = String(templateText || "").split(/\\r?\\n/);
        var cleaned = [];
        lines.forEach(function (rawLine) {
          var line = String(rawLine || "");
          if (!line.trim()) return;
          if (line.indexOf("PHTLeft.AssyTree") >= 0) return;
          cleaned.push(line);
        });
        return cleaned.join("\\n");
      }

      function codexTryCancelDashboard() {
        try {
          codexRunMacro("~ Activate \`main_dlg_cur\` \`dashInst0.Cancel\`;");
        } catch (ignore) {}
      }

      function codexBuildExtrudeFallbackCandidates(primaryDim) {
        var out = [];
        out.push(
          "~ Command \`ProCmdFtExtrude\`;\\n" +
          "~ Command \`ProCmdSketRectangle\` 1;\\n" +
          "~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 480 434 0 1 1618 924 1920 1200 776560;\\n" +
          "~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 480 434 0 0 1618 924 1920 1200 776650;\\n" +
          "~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 558 474 0 1 1618 924 1920 1200 777064;\\n" +
          "~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 558 474 0 0 1618 896 1920 1200 777475;\\n" +
          "~ Command \`ProCmdSketDone\`;\\n" +
          "~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`" + String(primaryDim) + "\`;\\n" +
          "~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;\\n" +
          "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;"
        );
        out.push(
          "~ Command \`ProCmdFtExtrude\`;\\n" +
          "~ Command \`ProCmdSketDone\`;\\n" +
          "~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`" + String(primaryDim) + "\`;\\n" +
          "~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;\\n" +
          "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;"
        );
        return out;
      }

      function codexBuildStepMacroCandidates(step, bindingCommand, stepMacro, macroVars, learnedMacroTemplates, learnedCommandPatterns, mergedDimMap) {
        var candidates = [];
        function pushCandidate(source, text) {
          var cmd = String(text || "").trim();
          if (!cmd) return;
          for (var i = 0; i < candidates.length; i += 1) {
            if (candidates[i].macroCommand === cmd) return;
          }
          candidates.push({
            source: source,
            macroCommand: cmd
          });
        }

        if (stepMacro) {
          pushCandidate("configured", codexResolveMacroCommandText(stepMacro.spec, macroVars));
        }

        if (learnedMacroTemplates && Object.prototype.hasOwnProperty.call(learnedMacroTemplates, bindingCommand)) {
          var normalizedTemplate = codexNormalizeLearnedMacroTemplate(learnedMacroTemplates[bindingCommand]);
          pushCandidate("learned_template", codexResolveMacroCommandText({ template: normalizedTemplate }, macroVars));
        }

        if (learnedCommandPatterns && Object.prototype.hasOwnProperty.call(learnedCommandPatterns, bindingCommand)) {
          pushCandidate("learned_pattern", codexBuildMacroFromCommandSequence(learnedCommandPatterns[bindingCommand], mergedDimMap));
        }

        pushCandidate("synthesized", codexSynthesizeStepMacro(bindingCommand, mergedDimMap, learnedCommandPatterns));

        if (bindingCommand === "ProCmdFtExtrude") {
          var primaryDim = codexPickPrimaryDimensionValue(mergedDimMap);
          var extrudeFallbacks = codexBuildExtrudeFallbackCandidates(primaryDim);
          extrudeFallbacks.forEach(function (text, idx) {
            pushCandidate("extrude_fallback_" + String(idx + 1), text);
          });
        }

        return candidates;
      }

      function codexSynthesizeStepMacro(command, dimMap, learnedCommandPatterns) {
        var cmd = String(command || "");
        var primaryDim = codexPickPrimaryDimensionValue(dimMap);
        var learned = learnedCommandPatterns || {};

        if (learned && Object.prototype.hasOwnProperty.call(learned, cmd)) {
          var learnedMacro = codexBuildMacroFromCommandSequence(learned[cmd], dimMap);
          if (learnedMacro) return learnedMacro;
        }

        if (cmd === "ProCmdFtExtrude") {
          return "~ Command \`ProCmdFtExtrude\`;\\n" +
            "~ Command \`ProCmdSketDone\`;\\n" +
            "~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`" + String(primaryDim) + "\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdFtRevolve") {
          return "~ Command \`ProCmdFtRevolve\`;\\n" +
            "~ Command \`ProCmdSketDone\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdHole") {
          return "~ Command \`ProCmdHole\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdRound") {
          return "~ Command \`ProCmdRound\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdChamfer") {
          return "~ Command \`ProCmdChamfer\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdFeatPattern") {
          return "~ Command \`ProCmdFeatPattern\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdFeatMirror") {
          return "~ Command \`ProCmdFeatMirror\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdSweep") {
          return "~ Command \`ProCmdSweep\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdBlend") {
          return "~ Command \`ProCmdBlend\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdShell") {
          return "~ Command \`ProCmdShell\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdDraft") {
          return "~ Command \`ProCmdDraft\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdRib") {
          return "~ Command \`ProCmdRib\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        if (cmd === "ProCmdDatumPlane" || cmd === "ProCmdDatumAxis" || cmd === "ProCmdDatumPoint" || cmd === "ProCmdDatumCsys") {
          return "~ Command \`" + cmd + "\`;\\n" +
            "~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;";
        }
        return "";
      }

      function codexExecuteRebuildFlowByMacro(request, sourceModel, session, commandFlow, overrideByFeature) {
        var macroReplay = request && request.macroReplay ? request.macroReplay : {};
        var commandMacroMap = macroReplay.commandMacroMap || {};
        var learnedCommandPatterns = macroReplay.learnedCommandPatterns || {};
        var learnedMacroTemplates = macroReplay.learnedMacroTemplates || {};
        var newPartMacroSpec = macroReplay.newPartMacro || {
          template: "~ Command \`ProCmdModelNew\`;\\n~ Activate \`new\` \`OK\`;"
        };

        var newPartVars = codexBuildMacroVars(request, null, {});
        var newPartCommand = codexResolveMacroCommandText(newPartMacroSpec, newPartVars);
        if (!newPartCommand) {
          return {
            ok: false,
            error: "newPartMacro resolved to empty command."
          };
        }

        try {
          codexRunMacro(newPartCommand);
        } catch (newPartEx) {
          return {
            ok: false,
            error: "Failed to run new-part macro: " + String(newPartEx),
            newPartCommand: newPartCommand
          };
        }

        var targetModel = codexGetWorkingModel(session);
        if (!targetModel) {
          return {
            ok: false,
            error: "After new-part macro, no active target model found."
          };
        }

        var activation = codexActivateModelWindow(session, targetModel);
        var stepResults = [];
        var createdSteps = 0;
        var appliedSteps = 0;
        var macroErrorSteps = 0;
        var unsupportedSteps = 0;
        var skippedSystemSteps = 0;
        var configuredMacroSteps = 0;
        var learnedTemplateSteps = 0;
        var synthesizedMacroSteps = 0;

        commandFlow.forEach(function (step) {
          var featureRef = step && step.featureRef ? step.featureRef : {};
          var sourceFeatureId = Number(featureRef.featureId);
          var sourceDimMap = step && step.parameters && step.parameters.dimensions
            ? step.parameters.dimensions
            : {};
          var overrideDimMap = overrideByFeature[String(sourceFeatureId)] || overrideByFeature[sourceFeatureId] || {};
          var mergedDimMap = codexMergeDimensionMaps(sourceDimMap, overrideDimMap);

          if ((step && step.replayStatus === "skip_system_scaffold") || (featureRef && featureRef.isSystemScaffold)) {
            skippedSystemSteps += 1;
            stepResults.push({
              step: step && step.step ? step.step : 0,
              command: step && step.command ? step.command : "UNKNOWN_COMMAND",
              status: "skip_system_scaffold",
              featureRef: featureRef
            });
            return;
          }

          var stepMacro = codexResolveStepMacroSpec(step, commandMacroMap);
          var macroVars = codexBuildMacroVars(request, step, mergedDimMap);
          var macroCommand = "";
          var macroSource = "unknown";
          var bindingCommand = stepMacro ? stepMacro.command : (step && step.command ? step.command : "");
          var macroCandidates = codexBuildStepMacroCandidates(
            step,
            bindingCommand,
            stepMacro,
            macroVars,
            learnedMacroTemplates,
            learnedCommandPatterns,
            mergedDimMap
          );
          if (!macroCandidates || macroCandidates.length === 0) {
            unsupportedSteps += 1;
            stepResults.push({
              step: step && step.step ? step.step : 0,
              command: step && step.command ? step.command : "UNKNOWN_COMMAND",
              status: "unsupported_command_for_synthesis",
              featureRef: featureRef,
              bindingCommand: bindingCommand,
              requestedDimensions: mergedDimMap
            });
            return;
          }

          var newFeatures = [];
          var attemptLogs = [];
          var chosen = null;
          for (var c = 0; c < macroCandidates.length; c += 1) {
            var candidate = macroCandidates[c];
            var beforeFeatures = codexGetFeatureObjects(targetModel) || [];
            var beforeIds = codexCaptureFeatureIdMap(targetModel);
            var beforeCount = beforeFeatures.length;
            var beforeMaxId = codexGetMaxFeatureId(targetModel);
            codexTryCancelDashboard();
            try {
              codexRunMacro(candidate.macroCommand);
              targetModel = codexGetWorkingModel(session) || targetModel;
              try {
                targetModel.Regenerate();
              } catch (regenIgnore) {}
              newFeatures = codexFindNewFeatures(targetModel, beforeIds);
              if ((!newFeatures || newFeatures.length === 0)) {
                var afterFeatures = codexGetFeatureObjects(targetModel) || [];
                var afterMaxId = codexGetMaxFeatureId(targetModel);
                if (afterFeatures.length > beforeCount) {
                  var delta = afterFeatures.slice(beforeCount);
                  if (delta && delta.length > 0) {
                    newFeatures = delta;
                  }
                } else if (afterMaxId > beforeMaxId) {
                  var maybeNew = codexGetFeatureById(targetModel, afterMaxId);
                  if (maybeNew) {
                    newFeatures = [maybeNew];
                  }
                }
              }
              if (newFeatures && newFeatures.length > 0) {
                chosen = candidate;
                attemptLogs.push({
                  source: candidate.source,
                  status: "success",
                  newFeatureCount: newFeatures.length
                });
                break;
              }
              attemptLogs.push({
                source: candidate.source,
                status: "no_new_feature"
              });
            } catch (macroEx) {
              attemptLogs.push({
                source: candidate.source,
                status: "error",
                errorString: String(macroEx)
              });
            }
          }

          if (!chosen || !newFeatures || newFeatures.length === 0) {
            macroErrorSteps += 1;
            stepResults.push({
              step: step && step.step ? step.step : 0,
              command: step && step.command ? step.command : "UNKNOWN_COMMAND",
              status: "macro_attempts_failed",
              featureRef: featureRef,
              bindingCommand: bindingCommand,
              attemptedCandidates: attemptLogs
            });
            return;
          }

          macroSource = chosen.source;
          macroCommand = chosen.macroCommand;
          if (macroSource === "configured") configuredMacroSteps += 1;
          else if (macroSource === "learned_template") learnedTemplateSteps += 1;
          else synthesizedMacroSteps += 1;

          createdSteps += 1;
          var createdFeature = newFeatures[newFeatures.length - 1];
          var applyResult = codexApplyDimensionMapToFeature(createdFeature, mergedDimMap);
          var orderFallback = null;
          if (applyResult.assignedCount === 0 && Object.keys(mergedDimMap).length > 0) {
            orderFallback = codexApplyDimensionMapToFeatureByOrder(createdFeature, mergedDimMap);
          }
          var assignedCount = applyResult.assignedCount + (orderFallback ? orderFallback.assignedCount : 0);
          if (assignedCount > 0) appliedSteps += 1;

          stepResults.push({
            step: step && step.step ? step.step : 0,
            command: step && step.command ? step.command : "UNKNOWN_COMMAND",
            status: assignedCount > 0 ? "created_and_dimensioned" : "created_no_dimension_match",
            featureRef: featureRef,
            bindingCommand: bindingCommand,
            macroSource: macroSource,
            macroCommand: macroCommand,
            attemptedCandidates: attemptLogs,
            createdFeature: {
              id: createdFeature.Id,
              name: createdFeature.Name || "",
              type: createdFeature.FeatTypeName || (createdFeature.FeatType ? createdFeature.FeatType.string() : ""),
              subType: createdFeature.FeatSubType || ""
            },
            requestedDimensions: mergedDimMap,
            result: applyResult,
            orderFallbackResult: orderFallback
          });
        });

        var regenerateStatus = "not_run";
        try {
          targetModel.Regenerate();
          regenerateStatus = "regenerated";
        } catch (regenEx) {
          regenerateStatus = String(regenEx);
        }

        var shouldSave = !(request && request.saveModel === false);
        var saveStatus = "skip_by_request";
        if (shouldSave) {
          try {
            targetModel.Save();
            saveStatus = "saved";
          } catch (saveEx) {
            saveStatus = String(saveEx);
          }
        }

        var response = {
          ok: true,
          executionMode: "command_synth_with_macro_runner",
          sourceModel: {
            fileName: sourceModel.FileName,
            fullName: sourceModel.FullName || sourceModel.FileName
          },
          targetModel: {
            fileName: targetModel.FileName,
            fullName: targetModel.FullName || targetModel.FileName,
            requestedName: request && request.newModelName ? request.newModelName : ""
          },
          learning: {
            learnedPatternCommands: Object.keys(learnedCommandPatterns || {}),
            learnedTemplateCommands: Object.keys(learnedMacroTemplates || {}),
            configuredMacroCommands: Object.keys(commandMacroMap || {})
          },
          activation: activation,
          replaySummary: {
            totalSteps: commandFlow.length,
            createdSteps: createdSteps,
            appliedSteps: appliedSteps,
            skippedSystemSteps: skippedSystemSteps,
            configuredMacroSteps: configuredMacroSteps,
            learnedTemplateSteps: learnedTemplateSteps,
            synthesizedMacroSteps: synthesizedMacroSteps,
            unsupportedSteps: unsupportedSteps,
            errorSteps: macroErrorSteps
          },
          regenerate: regenerateStatus,
          save: saveStatus,
          stepResults: stepResults
        };

        if (createdSteps === 0) {
          response.ok = false;
          response.error = "No feature was created during replay. Check stepResults[].status and macroSource for each step.";
        }

        return response;
      }

      function codexExecuteRebuildFlowByCopy(request, sourceModel, session, commandFlow, overrideByFeature) {
        var copyResult = codexTryCopyAndRetrieveModel(sourceModel, request && request.newModelName ? request.newModelName : "");
        if (!copyResult.ok || !copyResult.model) {
          return {
            ok: false,
            error: copyResult.error || "Failed to create target model copy.",
            sourceModel: {
              fileName: sourceModel.FileName,
              fullName: sourceModel.FullName || sourceModel.FileName
            },
            copyAttempts: copyResult.attempts || []
          };
        }

        var targetModel = copyResult.model;
        var activation = codexActivateModelWindow(session, targetModel);

        var stepResults = [];
        var stepApplied = 0;
        var stepMissingFeature = 0;
        var stepErrors = 0;

        commandFlow.forEach(function (step) {
          var featureRef = (step && step.featureRef) ? step.featureRef : {};
          var featureId = Number(featureRef.featureId);
          var sourceDimMap = step && step.parameters && step.parameters.dimensions
            ? step.parameters.dimensions
            : {};
          var overrideDimMap = overrideByFeature[String(featureId)] || overrideByFeature[featureId] || {};
          var mergedDimMap = codexMergeDimensionMaps(sourceDimMap, overrideDimMap);

          if (!featureId) {
            stepResults.push({
              step: step && step.step ? step.step : 0,
              command: step && step.command ? step.command : "UNKNOWN_COMMAND",
              status: "skip_invalid_feature_id",
              featureRef: featureRef
            });
            return;
          }

          var feature = codexGetFeatureById(targetModel, featureId);
          if (!feature) {
            stepMissingFeature += 1;
            stepResults.push({
              step: step && step.step ? step.step : 0,
              command: step && step.command ? step.command : "UNKNOWN_COMMAND",
              status: "missing_feature",
              featureRef: featureRef,
              requestedDimensions: mergedDimMap
            });
            return;
          }

          var applyResult = codexApplyDimensionMapToFeature(feature, mergedDimMap);
          if (applyResult.assignedCount > 0) stepApplied += 1;
          if (applyResult.updates.some(function (item) { return item.status === "error"; })) stepErrors += 1;

          stepResults.push({
            step: step && step.step ? step.step : 0,
            command: step && step.command ? step.command : "UNKNOWN_COMMAND",
            status: applyResult.assignedCount > 0 ? "applied" : "no_matching_dimensions",
            featureRef: featureRef,
            requestedDimensions: mergedDimMap,
            result: applyResult
          });
        });

        var regenerateStatus = "not_run";
        try {
          targetModel.Regenerate();
          regenerateStatus = "regenerated";
        } catch (regenEx) {
          regenerateStatus = String(regenEx);
        }

        var shouldSave = !(request && request.saveModel === false);
        var saveStatus = "skip_by_request";
        if (shouldSave) {
          try {
            targetModel.Save();
            saveStatus = "saved";
          } catch (saveEx) {
            saveStatus = String(saveEx);
          }
        }

        return {
          ok: true,
          executionMode: "copy_rebuild_with_dimension_replay",
          sourceModel: {
            fileName: sourceModel.FileName,
            fullName: sourceModel.FullName || sourceModel.FileName
          },
          targetModel: {
            fileName: targetModel.FileName,
            fullName: targetModel.FullName || targetModel.FileName,
            requestedName: request && request.newModelName ? request.newModelName : "",
            usedName: copyResult.usedName
          },
          copyMethod: copyResult.method,
          copyAttempts: copyResult.attempts,
          activation: activation,
          replaySummary: {
            totalSteps: commandFlow.length,
            appliedSteps: stepApplied,
            missingFeatureSteps: stepMissingFeature,
            errorSteps: stepErrors
          },
          regenerate: regenerateStatus,
          save: saveStatus,
          stepResults: stepResults
        };
      }

      function codexExecuteRebuildFlow(request) {
        try {
          var session = pfcGetCurrentSession();
          var sourceModel = codexGetWorkingModel(session);
          if (!sourceModel) {
            return { ok: false, error: "No active model in Creo." };
          }

          var flow = request && request.flow ? request.flow : null;
          var commandFlow = flow && flow.commandFlow ? flow.commandFlow : [];
          if (!commandFlow || commandFlow.length === 0) {
            return { ok: false, error: "Missing flow.commandFlow, run model inspection first." };
          }

          var overrideByFeature = request && request.overrideDimensionsByFeature ? request.overrideDimensionsByFeature : {};
          if (request && request.overrideFeatureId && request.overrideDimensions) {
            overrideByFeature[String(Number(request.overrideFeatureId))] = request.overrideDimensions;
          }

          var mode = request && request.mode ? String(request.mode) : "command_synth";
          if (mode === "copy_rebuild") {
            return codexExecuteRebuildFlowByCopy(request, sourceModel, session, commandFlow, overrideByFeature);
          }

          var macroReplayResult = codexExecuteRebuildFlowByMacro(request, sourceModel, session, commandFlow, overrideByFeature);
          if (macroReplayResult && macroReplayResult.ok) {
            return macroReplayResult;
          }

          var shouldTryFallback = !(request && request.disableAutoCopyFallback === true);
          var isNoCreateFailure = macroReplayResult &&
            macroReplayResult.error &&
            String(macroReplayResult.error).indexOf("No feature was created during replay") >= 0;
          if (shouldTryFallback && isNoCreateFailure) {
            var fallbackResult = codexExecuteRebuildFlowByCopy(request, sourceModel, session, commandFlow, overrideByFeature);
            if (fallbackResult && fallbackResult.ok) {
              fallbackResult.fallback = {
                triggered: true,
                reason: "macro_replay_created_zero_features",
                fromMode: "command_synth_with_macro_runner",
                macroReplaySummary: macroReplayResult.replaySummary || null,
                macroReplayStepResults: macroReplayResult.stepResults || []
              };
              return fallbackResult;
            }

            return {
              ok: false,
              error: "Macro replay created zero features, and copy fallback also failed.",
              macroReplay: macroReplayResult,
              fallback: fallbackResult
            };
          }

          return macroReplayResult;
        } catch (ex) {
          return {
            ok: false,
            error: "Execute rebuild failed: " + String(ex)
          };
        }
      }

      function codexInferCommandCandidates(featureTypeName, featureSubType, featureName) {
        var t = String(featureTypeName || "").toLowerCase();
        var s = String(featureSubType || "").toLowerCase();
        var n = String(featureName || "").toLowerCase();
        var out = [];

        function add(cmd) {
          if (out.indexOf(cmd) < 0) out.push(cmd);
        }

        if (s.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (s.indexOf("protrusion") >= 0 || t.indexOf("protrusion") >= 0 || t.indexOf("boss") >= 0) add("ProCmdFtExtrude");
        if (s.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (s.indexOf("round") >= 0 || t.indexOf("round") >= 0) add("ProCmdRound");
        if (s.indexOf("chamfer") >= 0 || t.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (s.indexOf("pattern") >= 0 || t.indexOf("pattern") >= 0) add("ProCmdFeatPattern");
        if (s.indexOf("shell") >= 0 || t.indexOf("shell") >= 0) add("ProCmdShell");
        if (s.indexOf("draft") >= 0 || t.indexOf("draft") >= 0) add("ProCmdDraft");
        if (s.indexOf("mirror") >= 0 || t.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (s.indexOf("rib") >= 0 || t.indexOf("rib") >= 0) add("ProCmdRib");
        if (s.indexOf("hole") >= 0 || t.indexOf("hole") >= 0) add("ProCmdHole");
        if (s.indexOf("sweep") >= 0 || t.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (s.indexOf("blend") >= 0 || t.indexOf("blend") >= 0) add("ProCmdBlend");

        if (t.indexOf("datum plane") >= 0 || t === "datumplane") add("ProCmdDatumPlane");
        if (t.indexOf("datum axis") >= 0 || t === "datumaxis") add("ProCmdDatumAxis");
        if (t.indexOf("datum point") >= 0 || t === "datumpoint") add("ProCmdDatumPoint");
        if (t.indexOf("csys") >= 0 || t.indexOf("coord") >= 0) add("ProCmdDatumCsys");
        /*

        if (n.indexOf("拉伸") >= 0 || n.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (n.indexOf("旋转") >= 0 || n.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (n.indexOf("倒圆角") >= 0 || n.indexOf("圆角") >= 0 || n.indexOf("round") >= 0) add("ProCmdRound");
        if (n.indexOf("倒角") >= 0 || n.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (n.indexOf("孔") >= 0 || n.indexOf("hole") >= 0) add("ProCmdHole");
        if (n.indexOf("扫描") >= 0 || n.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (n.indexOf("混合") >= 0 || n.indexOf("blend") >= 0) add("ProCmdBlend");
        if (n.indexOf("阵列") >= 0 || n.indexOf("pattern") >= 0 || n.indexOf("复制") >= 0) add("ProCmdFeatPattern");
        if (n.indexOf("镜像") >= 0 || n.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (n.indexOf("基准面") >= 0) add("ProCmdDatumPlane");
        if (n.indexOf("基准轴") >= 0) add("ProCmdDatumAxis");
        if (n.indexOf("坐标系") >= 0 || n.indexOf("csys") >= 0) add("ProCmdDatumCsys");

        */
        /*
        if (n.indexOf("\u62c9\u4f38") >= 0 || n.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (n.indexOf("\u65cb\u8f6c") >= 0 || n.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (n.indexOf("\u5012\u5706\u89d2") >= 0 || n.indexOf("\u5706\u89d2") >= 0 || n.indexOf("round") >= 0) add("ProCmdRound");
        if (n.indexOf("\u5012\u89d2") >= 0 || n.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (n.indexOf("\u5b54") >= 0 || n.indexOf("hole") >= 0) add("ProCmdHole");
        if (n.indexOf("\u626b\u63cf") >= 0 || n.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (n.indexOf("\u6df7\u5408") >= 0 || n.indexOf("blend") >= 0) add("ProCmdBlend");
        if (n.indexOf("\u9635\u5217") >= 0 || n.indexOf("pattern") >= 0 || n.indexOf("\u590d\u5236") >= 0) add("ProCmdFeatPattern");
        if (n.indexOf("\u955c\u50cf") >= 0 || n.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (n.indexOf("\u57fa\u51c6\u9762") >= 0) add("ProCmdDatumPlane");
        if (n.indexOf("\u57fa\u51c6\u8f74") >= 0) add("ProCmdDatumAxis");
        if (n.indexOf("\u5750\u6807\u7cfb") >= 0 || n.indexOf("csys") >= 0) add("ProCmdDatumCsys");

        */
        if (n.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (n.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (n.indexOf("round") >= 0 || n.indexOf("fillet") >= 0) add("ProCmdRound");
        if (n.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (n.indexOf("hole") >= 0 || n.indexOf("drill") >= 0) add("ProCmdHole");
        if (n.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (n.indexOf("blend") >= 0) add("ProCmdBlend");
        if (n.indexOf("pattern") >= 0 || n.indexOf("copy") >= 0) add("ProCmdFeatPattern");
        if (n.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (n.indexOf("datum plane") >= 0 || n.indexOf("plane") >= 0) add("ProCmdDatumPlane");
        if (n.indexOf("datum axis") >= 0 || n.indexOf("axis") >= 0) add("ProCmdDatumAxis");
        if (n.indexOf("csys") >= 0 || n.indexOf("coord") >= 0) add("ProCmdDatumCsys");

        if (out.length === 0) add("UNKNOWN_COMMAND");
        return out;
      }

      function codexIsSystemScaffoldFeature(feature) {
        var typeName = String((feature && feature.type) || "").toLowerCase();
        var name = String((feature && feature.name) || "").toUpperCase();
        var command = feature && feature.commandCandidates && feature.commandCandidates.length
          ? String(feature.commandCandidates[0] || "")
          : "";

        if (command === "ProCmdDatumPlane" || command === "ProCmdDatumAxis" || command === "ProCmdDatumPoint" || command === "ProCmdDatumCsys") {
          return true;
        }
        if (typeName.indexOf("datum") >= 0 || typeName.indexOf("csys") >= 0 || typeName.indexOf("coord") >= 0) {
          return true;
        }
        if (name === "RIGHT" || name === "TOP" || name === "FRONT" || name.indexOf("PRT_CSYS_DEF") >= 0) {
          return true;
        }
        return false;
      }

      function codexInspectActiveModel() {
        try {
          var session = pfcGetCurrentSession();
          var model = codexGetWorkingModel(session);
          if (!model) {
            return { error: "No active model in Creo." };
          }

          var features = [];
          var featureObjects = codexGetFeatureObjects(model) || [];

          featureObjects.forEach(function (feat) {
            if (!feat) {
              return;
            }

            features.push({
              id: feat.Id,
              name: feat.Name || "",
              type: feat.FeatTypeName || (feat.FeatType ? feat.FeatType.string() : ""),
              subType: feat.FeatSubType || "",
              dimensions: codexListFeatureDimensions(feat),
              commandCandidates: codexInferCommandCandidates(
                feat.FeatTypeName || (feat.FeatType ? feat.FeatType.string() : ""),
                feat.FeatSubType || "",
                feat.Name || ""
              ),
              isSystemScaffold: codexIsSystemScaffoldFeature({
                name: feat.Name || "",
                type: feat.FeatTypeName || (feat.FeatType ? feat.FeatType.string() : ""),
                commandCandidates: codexInferCommandCandidates(
                  feat.FeatTypeName || (feat.FeatType ? feat.FeatType.string() : ""),
                  feat.FeatSubType || "",
                  feat.Name || ""
                )
              })
            });
          });

          return {
            model: {
              fileName: model.FileName,
              fullName: model.FullName || model.FileName
            },
            readMethod: codexLastFeatureReadMethod,
            readLog: codexLastFeatureReadLog,
            featureCount: features.length,
            features: features
          };
        } catch (inspectEx) {
          return {
            error: "Inspect failed: " + String(inspectEx),
            readMethod: codexLastFeatureReadMethod,
            readLog: codexLastFeatureReadLog
          };
        }
      }

      function codexApplyTemplateDimensions(request) {
        var session = pfcGetCurrentSession();
        var model = codexGetWorkingModel(session);
        if (!model) {
          return { ok: false, error: "No active model in Creo." };
        }

        var featureId = Number(request.featureId);
        if (!featureId) {
          return { ok: false, error: "Missing featureId." };
        }

        var feature = codexGetFeatureById(model, featureId);
        if (!feature) {
          return { ok: false, error: "Feature not found: " + featureId };
        }

        var dimObjects = feature.ListSubItems(pfcModelItemType.ITEM_DIMENSION) || [];
        var dimensionMap = {};

        dimObjects.forEach(function (dim) {
          var key = String(dim.Symbol || "").toLowerCase();
          dimensionMap[key] = {
            id: dim.Id,
            symbol: dim.Symbol,
            value: dim.DimValue,
            object: dim
          };
        });

        var updates = [];
        Object.keys(request.assignments || {}).forEach(function (logicalName) {
          var assignment = request.assignments[logicalName];
          if (!assignment) {
            return;
          }

          var dimSymbol = String(assignment.symbol || "").toLowerCase();
          var target = dimensionMap[dimSymbol];
          if (!target) {
            updates.push({
              logicalName: logicalName,
              symbol: assignment.symbol,
              status: "missing"
            });
            return;
          }

          try {
            target.object.DimValue = Number(assignment.value);
            updates.push({
              logicalName: logicalName,
              symbol: target.symbol,
              dimensionId: target.id,
              value: Number(assignment.value),
              status: "assigned"
            });
          } catch (assignEx) {
            updates.push({
              logicalName: logicalName,
              symbol: target.symbol,
              dimensionId: target.id,
              value: Number(assignment.value),
              status: "error",
              errorString: String(assignEx)
            });
          }
        });

        var regen = "not_run";
        try {
          model.Regenerate();
          regen = "regenerated";
        } catch (regenEx) {
          regen = String(regenEx);
        }
        return {
          ok: true,
          model: model.FileName,
          featureId: featureId,
          updates: updates,
          regenerate: regen
        };
      }

      function codexLearnFeatureTemplate(request) {
        var session = pfcGetCurrentSession();
        var model = codexGetWorkingModel(session);
        if (!model) {
          return { ok: false, error: "No active model in Creo." };
        }

        var featureId = Number(request.featureId);
        if (!featureId) {
          return { ok: false, error: "Missing featureId." };
        }

        var feature = codexGetFeatureById(model, featureId);
        if (!feature) {
          return { ok: false, error: "Feature not found: " + featureId };
        }

        return {
          ok: true,
          model: {
            fileName: model.FileName,
            fullName: model.FullName || model.FileName
          },
          feature: {
            id: feature.Id,
            name: feature.Name || "",
            type: feature.FeatTypeName || (feature.FeatType ? feature.FeatType.string() : ""),
            subType: feature.FeatSubType || "",
            dimensions: codexListFeatureDimensions(feature)
          }
        };
      }
    </script>
    <style>
      :root {
        --bg: #eff4f8;
        --card: rgba(255, 255, 255, 0.92);
        --ink: #10212f;
        --muted: #566576;
        --accent: #0b6e4f;
        --accent-2: #174a7e;
        --warn: #b35c00;
        --line: #d5dfe7;
        --soft: #f7fafc;
      }
      * { box-sizing: border-box; }
      body {
        margin: 0;
        font-family: "Segoe UI", "Microsoft YaHei UI", sans-serif;
        color: var(--ink);
        background:
          radial-gradient(circle at 15% 20%, rgba(11, 110, 79, 0.12), transparent 26%),
          radial-gradient(circle at 88% 12%, rgba(23, 74, 126, 0.12), transparent 24%),
          linear-gradient(180deg, #f9fbfd 0%, var(--bg) 100%);
      }
      main {
        max-width: 1240px;
        margin: 0 auto;
        padding: 28px 20px 40px;
      }
      h1 {
        margin: 0 0 10px;
        font-size: 34px;
      }
      p {
        margin: 0;
        color: var(--muted);
        line-height: 1.55;
      }
      .grid {
        display: grid;
        grid-template-columns: 380px 1fr;
        gap: 18px;
        margin-top: 22px;
      }
      .card {
        background: var(--card);
        border: 1px solid var(--line);
        border-radius: 18px;
        padding: 18px;
        box-shadow: 0 18px 44px rgba(16, 33, 47, 0.06);
        backdrop-filter: blur(10px);
      }
      .card h2 {
        margin: 0 0 14px;
        font-size: 18px;
      }
      .field {
        display: grid;
        gap: 6px;
        margin-bottom: 12px;
      }
      .row-2,
      .row-3 {
        display: grid;
        gap: 10px;
      }
      .row-2 { grid-template-columns: repeat(2, 1fr); }
      .row-3 { grid-template-columns: repeat(3, 1fr); }
      label {
        font-size: 13px;
        color: var(--muted);
      }
      input, select, textarea {
        width: 100%;
        border: 1px solid var(--line);
        border-radius: 10px;
        padding: 10px 12px;
        font: inherit;
        background: white;
        color: var(--ink);
      }
      textarea {
        min-height: 120px;
        resize: vertical;
      }
      button {
        border: 0;
        border-radius: 11px;
        padding: 11px 15px;
        font: inherit;
        cursor: pointer;
      }
      button.primary {
        background: var(--accent);
        color: white;
      }
      button.secondary {
        background: var(--accent-2);
        color: white;
      }
      button.ghost {
        background: #edf3f8;
        color: var(--ink);
      }
      .actions {
        display: flex;
        flex-wrap: wrap;
        gap: 10px;
        margin-top: 16px;
      }
      .note {
        margin-top: 12px;
        padding: 12px 14px;
        border-radius: 12px;
        background: #fff8ef;
        color: var(--warn);
        font-size: 13px;
        line-height: 1.55;
      }
      .status {
        margin-top: 14px;
        padding: 12px 14px;
        border: 1px solid var(--line);
        border-radius: 12px;
        background: var(--soft);
        min-height: 48px;
        white-space: pre-wrap;
      }
      .panel {
        display: grid;
        gap: 16px;
      }
      .template-output {
        display: grid;
        gap: 12px;
      }
      .pill {
        display: inline-block;
        padding: 4px 10px;
        border-radius: 999px;
        background: #e6f4ef;
        color: var(--accent);
        font-size: 12px;
        font-weight: 600;
      }
      .features {
        display: grid;
        gap: 12px;
        max-height: 560px;
        overflow: auto;
        padding-right: 4px;
      }
      .feature {
        border: 1px solid var(--line);
        border-radius: 14px;
        padding: 14px;
        background: white;
      }
      .feature h3 {
        margin: 0 0 8px;
        font-size: 16px;
      }
      .meta {
        font-size: 13px;
        color: var(--muted);
        margin-bottom: 10px;
      }
      table {
        width: 100%;
        border-collapse: collapse;
        font-size: 13px;
      }
      th, td {
        padding: 6px 8px;
        border-bottom: 1px solid #e9eef3;
        text-align: left;
        vertical-align: top;
      }
      th {
        color: var(--muted);
        font-weight: 600;
      }
      code {
        font-family: Consolas, "Courier New", monospace;
        font-size: 12px;
      }
      pre {
        margin: 0;
        padding: 14px;
        border-radius: 14px;
        background: #0f1720;
        color: #d7e2ee;
        overflow: auto;
        font-size: 12px;
        line-height: 1.5;
      }
      @media (max-width: 980px) {
        .grid {
          grid-template-columns: 1fr;
        }
      }
    </style>
  </head>
  <body>
    <main>
      <h1>Creo 参数化建模面板</h1>
      <p>这版改成了文档可验证的参数驱动路线：先读取当前 Creo 模型里的原生特征和尺寸，再把你输入的宽深高或直径高度写回这些尺寸并再生。</p>
      <div class="grid">
        <section class="card">
          <h2>输入与绑定</h2>
          <div class="field">
            <label for="prompt">自然语言描述</label>
            <textarea id="prompt"></textarea>
          </div>
          <div class="field">
            <label for="shape">形状</label>
            <select id="shape">
              <option value="block">长方体</option>
              <option value="cylinder">圆柱</option>
            </select>
          </div>
          <div id="blockFields" class="row-3">
            <div class="field">
              <label for="width">宽</label>
              <input id="width" type="number" step="0.01">
            </div>
            <div class="field">
              <label for="depth">深</label>
              <input id="depth" type="number" step="0.01">
            </div>
            <div class="field">
              <label for="height">高</label>
              <input id="height" type="number" step="0.01">
            </div>
          </div>
          <div id="cylinderFields" class="row-2" hidden>
            <div class="field">
              <label for="diameter">直径</label>
              <input id="diameter" type="number" step="0.01">
            </div>
            <div class="field">
              <label for="cylHeight">高度</label>
              <input id="cylHeight" type="number" step="0.01">
            </div>
          </div>
          <div class="row-2">
            <div class="field">
              <label for="featureId">目标特征 ID</label>
              <input id="featureId" type="number" step="1">
            </div>
            <div class="field">
              <label for="featureName">目标特征名</label>
              <input id="featureName" type="text">
            </div>
          </div>
          <div class="row-2">
            <div class="field">
              <label for="newModelName">New model name</label>
              <input id="newModelName" type="text" placeholder="e.g. screw_m1_rebuild">
            </div>
            <div class="field">
              <label for="saveNewModel">Save model after replay</label>
              <select id="saveNewModel">
                <option value="yes">Yes</option>
                <option value="no">No</option>
              </select>
            </div>
          </div>
          <div id="blockBindingFields" class="row-3">
            <div class="field">
              <label for="widthSymbol">宽绑定尺寸名</label>
              <input id="widthSymbol" type="text" placeholder="例如 sd3">
            </div>
            <div class="field">
              <label for="depthSymbol">深绑定尺寸名</label>
              <input id="depthSymbol" type="text" placeholder="例如 sd4">
            </div>
            <div class="field">
              <label for="heightSymbol">高绑定尺寸名</label>
              <input id="heightSymbol" type="text" placeholder="例如 sd5">
            </div>
          </div>
          <div id="cylinderBindingFields" class="row-2" hidden>
            <div class="field">
              <label for="diameterSymbol">直径绑定尺寸名</label>
              <input id="diameterSymbol" type="text" placeholder="例如 sd2">
            </div>
            <div class="field">
              <label for="cylHeightSymbol">高度绑定尺寸名</label>
              <input id="cylHeightSymbol" type="text" placeholder="例如 sd3">
            </div>
          </div>
          <div class="actions">
            <button class="secondary" id="inspectBtn">读取当前模型</button>
            <button class="primary" id="applyBtn">写入尺寸并再生</button>
            <button class="secondary" id="learnBtn">学习当前特征</button>
            <button class="ghost" id="planBtn">刷新计划</button>
            <button class="ghost" id="macroBtn">运行新建零件宏</button>
            <button class="primary" id="executeRebuildBtn">Execute rebuild flow to new model</button>
          </div>
          <div class="note">
            文档结论：<code>pfcSolid.CreateFeature(...)</code> 在 CreoJS 文档中标记为 <code>Not implemented in the current release</code>。所以这里走的是更稳的“Creo 原生模板特征 + 官方尺寸 API”路线。
          </div>
          <div class="status" id="status">等待操作。</div>
        </section>
        <section class="panel">
          <section class="card">
            <h2>当前计划</h2>
            <pre id="planView"></pre>
          </section>
          <section class="card">
            <h2>学习结果</h2>
            <div class="template-output">
              <div><span class="pill">样板零件 -> 模板 JSON</span></div>
              <pre id="templateView"></pre>
              <div class="actions">
                <button class="ghost" id="downloadTemplateBtn">导出 learned_template.json</button>
              </div>
            </div>
          </section>
          <section class="card">
            <h2>模型探测结果</h2>
            <div class="features" id="features"></div>
          </section>
          <section class="card">
            <h2>模型树命令识别</h2>
            <div class="template-output">
              <pre id="commandView"></pre>
              <div class="actions">
                <button class="ghost" id="downloadCommandsBtn">导出 model_tree_commands.json</button>
              </div>
            </div>
          </section>
          <section class="card">
            <h2>正向重建命令流</h2>
            <div class="template-output">
              <pre id="rebuildView"></pre>
              <div class="actions">
                <button class="ghost" id="downloadRebuildBtn">导出 model_rebuild_flow.json</button>
              </div>
            </div>
          </section>
          <section class="card">
            <h2>Rebuild execution result</h2>
            <div class="template-output">
              <pre id="rebuildExecView"></pre>
              <div class="actions">
                <button class="ghost" id="downloadRebuildExecBtn">Export model_rebuild_execution.json</button>
              </div>
            </div>
          </section>
        </section>
      </div>
    </main>
    <script>
      const bootstrap = ${payload};
      const promptEl = document.getElementById("prompt");
      const shapeEl = document.getElementById("shape");
      const widthEl = document.getElementById("width");
      const depthEl = document.getElementById("depth");
      const heightEl = document.getElementById("height");
      const diameterEl = document.getElementById("diameter");
      const cylHeightEl = document.getElementById("cylHeight");
      const featureIdEl = document.getElementById("featureId");
      const featureNameEl = document.getElementById("featureName");
      const newModelNameEl = document.getElementById("newModelName");
      const saveNewModelEl = document.getElementById("saveNewModel");
      const widthSymbolEl = document.getElementById("widthSymbol");
      const depthSymbolEl = document.getElementById("depthSymbol");
      const heightSymbolEl = document.getElementById("heightSymbol");
      const diameterSymbolEl = document.getElementById("diameterSymbol");
      const cylHeightSymbolEl = document.getElementById("cylHeightSymbol");
      const blockFields = document.getElementById("blockFields");
      const cylinderFields = document.getElementById("cylinderFields");
      const blockBindingFields = document.getElementById("blockBindingFields");
      const cylinderBindingFields = document.getElementById("cylinderBindingFields");
      const statusEl = document.getElementById("status");
      const planViewEl = document.getElementById("planView");
      const templateViewEl = document.getElementById("templateView");
      const commandViewEl = document.getElementById("commandView");
      const rebuildViewEl = document.getElementById("rebuildView");
      const rebuildExecViewEl = document.getElementById("rebuildExecView");
      const featuresEl = document.getElementById("features");
      let learnedTemplate = null;
      let latestCommandReport = null;
      let latestRebuildFlow = null;
      let latestRebuildExecution = null;
      let latestInspectResult = null;

      function setStatus(message) {
        statusEl.textContent = message;
      }

      async function callCreoJson(expression) {
        const wrapped = "JSON.stringify(" + expression + ")";
        const raw = await CreoJS.$CALL(wrapped);
        if (raw == null) {
          return null;
        }
        if (typeof raw === "string") {
          try {
            return JSON.parse(raw);
          } catch (parseError) {
            return {
              __parseError: String(parseError),
              __raw: String(raw)
            };
          }
        }
        return raw;
      }

      function getActiveBinding(shape) {
        return (bootstrap.config.templateBindings && bootstrap.config.templateBindings[shape]) || {};
      }

      function updateShapeFields() {
        const isBlock = shapeEl.value === "block";
        blockFields.hidden = !isBlock;
        blockBindingFields.hidden = !isBlock;
        cylinderFields.hidden = isBlock;
        cylinderBindingFields.hidden = isBlock;
      }

      function readFormState() {
        const shape = shapeEl.value;
        const requestedDimensions = shape === "block"
          ? {
              shape,
              width: Number(widthEl.value || 0),
              depth: Number(depthEl.value || 0),
              height: Number(heightEl.value || 0)
            }
          : {
              shape,
              diameter: Number(diameterEl.value || 0),
              height: Number(cylHeightEl.value || 0)
            };

        const dimensionBindings = shape === "block"
          ? {
              width: widthSymbolEl.value.trim(),
              depth: depthSymbolEl.value.trim(),
              height: heightSymbolEl.value.trim()
            }
          : {
              diameter: diameterSymbolEl.value.trim(),
              height: cylHeightSymbolEl.value.trim()
            };

        return {
          prompt: promptEl.value.trim(),
          shape,
          featureId: featureIdEl.value.trim(),
          featureName: featureNameEl.value.trim(),
          newModelName: newModelNameEl.value.trim(),
          saveNewModel: saveNewModelEl.value === "yes",
          requestedDimensions,
          dimensionBindings
        };
      }

      function refreshPlan() {
        const state = readFormState();
        planViewEl.textContent = JSON.stringify({
          workflow: "template_dimensions + rebuild_flow_execution",
          targetFeatureId: state.featureId,
          targetFeatureName: state.featureName,
          targetNewModelName: state.newModelName,
          saveNewModel: state.saveNewModel,
          requestedDimensions: state.requestedDimensions,
          dimensionBindings: state.dimensionBindings,
          apiCalls: [
            ...bootstrap.executionPlan[0].apiCalls,
            "session.RunMacro(new_part_macro)",
            "session.RunMacro(synthesized_feature_macro)",
            "model.Save()"
          ]
        }, null, 2);
      }

      function buildCommandReport(data) {
        const features = (data && data.features) || [];
        const commands = [];
        features.forEach((feature) => {
          const candidates = feature.commandCandidates && feature.commandCandidates.length > 0
            ? feature.commandCandidates
            : ["UNKNOWN_COMMAND"];
          commands.push({
            featureId: feature.id,
            featureName: feature.name || "",
            featureType: feature.type || "",
            featureSubType: feature.subType || "",
            primaryCommand: candidates[0],
            commandCandidates: candidates,
            dimensionCount: (feature.dimensions || []).length
          });
        });

        return {
          generatedAt: new Date().toISOString(),
          model: data && data.model ? data.model : {},
          featureCount: features.length,
          commandCount: commands.length,
          commands
        };
      }

      function renderCommandReport(data) {
        latestCommandReport = buildCommandReport(data);
        commandViewEl.textContent = JSON.stringify(latestCommandReport, null, 2);
      }

      function isRebuildSupportedCommand(command) {
        const supported = [
          "ProCmdFtExtrude",
          "ProCmdFtRevolve",
          "ProCmdHole",
          "ProCmdRound",
          "ProCmdChamfer",
          "ProCmdFeatPattern",
          "ProCmdFeatMirror",
          "ProCmdSweep",
          "ProCmdBlend",
          "ProCmdShell",
          "ProCmdDraft",
          "ProCmdRib",
          "ProCmdDatumPlane",
          "ProCmdDatumAxis",
          "ProCmdDatumPoint",
          "ProCmdDatumCsys"
        ];
        return supported.indexOf(command) >= 0;
      }

      function buildForwardRebuildFlow(data) {
        const features = (data && data.features) || [];
        let supportedCount = 0;
        let executableCount = 0;
        let scaffoldSkipCount = 0;
        const commandFlow = features.map((feature, index) => {
          const candidates = (feature.commandCandidates && feature.commandCandidates.length > 0)
            ? feature.commandCandidates
            : ["UNKNOWN_COMMAND"];
          const primary = candidates[0];
          const isScaffold = !!(feature && feature.isSystemScaffold);
          const supported = isRebuildSupportedCommand(primary);
          if (!isScaffold && supported) {
            supportedCount += 1;
          }
          if (isScaffold) {
            scaffoldSkipCount += 1;
          } else {
            executableCount += 1;
          }
          const dimMap = {};
          (feature.dimensions || []).forEach((dim) => {
            dimMap[String(dim.symbol || "")] = dim.value;
          });

          return {
            step: index + 1,
            command: primary,
            commandCandidates: candidates,
            featureRef: {
              featureId: feature.id,
              featureName: feature.name || "",
              featureType: feature.type || "",
              featureSubType: feature.subType || "",
              isSystemScaffold: isScaffold
            },
            parameters: {
              dimensions: dimMap
            },
            replayStatus: isScaffold
              ? "skip_system_scaffold"
              : (supported ? "supported" : "manual_required")
          };
        });

        const coverage = executableCount > 0
          ? Number((supportedCount / executableCount).toFixed(4))
          : 0;

        return {
          generatedAt: new Date().toISOString(),
          model: data && data.model ? data.model : {},
          totalFeatures: features.length,
          executableFeatures: executableCount,
          skippedSystemScaffoldFeatures: scaffoldSkipCount,
          replayableFeatures: supportedCount,
          replayCoverage: coverage,
          notes: [
            "Flow keeps model-tree feature order from the current read result.",
            "System scaffold features (datum/csys/default planes) are marked skip_system_scaffold.",
            "manual_required means command was recognized weakly or unavailable for deterministic replay.",
            "Reference selections and sketch constraints may still need user or template assistance."
          ],
          commandFlow
        };
      }

      function renderRebuildFlow(data) {
        latestRebuildFlow = buildForwardRebuildFlow(data);
        rebuildViewEl.textContent = JSON.stringify(latestRebuildFlow, null, 2);
      }

      function downloadCommandReport() {
        if (!latestCommandReport) {
          setStatus("先点“读取当前模型”，再导出命令识别结果。");
          return;
        }
        const blob = new Blob([JSON.stringify(latestCommandReport, null, 2)], { type: "application/json;charset=utf-8" });
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = "model_tree_commands.json";
        link.click();
        URL.revokeObjectURL(link.href);
      }

      function downloadRebuildFlow() {
        if (!latestRebuildFlow) {
          setStatus("先点“读取当前模型”，再导出正向重建命令流。");
          return;
        }
        const blob = new Blob([JSON.stringify(latestRebuildFlow, null, 2)], { type: "application/json;charset=utf-8" });
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = "model_rebuild_flow.json";
        link.click();
        URL.revokeObjectURL(link.href);
      }

      function buildOverrideDimensionsFromForm(state) {
        const out = {};
        Object.keys(state.dimensionBindings || {}).forEach((logicalName) => {
          const symbol = String(state.dimensionBindings[logicalName] || "").trim();
          const value = Number(state.requestedDimensions[logicalName]);
          if (symbol && !Number.isNaN(value)) {
            out[symbol] = value;
          }
        });
        return out;
      }

      function extractCommandSequenceFromMacroTemplate(template) {
        const sequence = [];
        const text = String(template || "");
        const regex = /~\\s*Command\\s+\`([^\`]+)\`\\s*;/g;
        let match = null;
        while ((match = regex.exec(text)) !== null) {
          const command = String(match[1] || "").trim();
          if (command) {
            sequence.push(command);
          }
        }
        return sequence;
      }

      function learnCommandPatternsFromMacroExamples(macros) {
        const patterns = {};
        Object.keys(macros || {}).forEach((macroKey) => {
          const item = macros[macroKey] || {};
          if (!item.template) return;

          const seq = extractCommandSequenceFromMacroTemplate(item.template);
          if (!seq.length) return;

          const explicitKey = item.commandKey ? String(item.commandKey).trim() : "";
          let targetCommand = explicitKey;
          if (!targetCommand) {
            targetCommand = seq.find((cmd) => cmd.startsWith("ProCmd") && cmd !== "ProCmdModelNew") || "";
          }
          if (!targetCommand) return;

          if (!patterns[targetCommand]) {
            patterns[targetCommand] = seq;
          }
        });
        return patterns;
      }

      function learnMacroTemplatesFromMacroExamples(macros) {
        const templates = {};
        Object.keys(macros || {}).forEach((macroKey) => {
          const item = macros[macroKey] || {};
          if (!item.template) return;

          const seq = extractCommandSequenceFromMacroTemplate(item.template);
          if (!seq.length) return;

          const explicitKey = item.commandKey ? String(item.commandKey).trim() : "";
          let targetCommand = explicitKey;
          if (!targetCommand) {
            targetCommand = seq.find((cmd) => cmd.startsWith("ProCmd") && cmd !== "ProCmdModelNew") || "";
          }
          if (!targetCommand) return;

          if (!templates[targetCommand]) {
            templates[targetCommand] = String(item.template);
          }
        });
        return templates;
      }

      function buildReplayConfigFromRunnerConfig() {
        const config = bootstrap.config || {};
        const macros = config.macros || {};
        const commandMacroMap = { ...(config.commandMacroMap || {}) };
        const learnedCommandPatterns = learnCommandPatternsFromMacroExamples(macros);
        const learnedMacroTemplates = learnMacroTemplatesFromMacroExamples(macros);

        let newPartMacro = null;
        if (macros.new_part && macros.new_part.mapkeyName) {
          newPartMacro = { mapkeyName: String(macros.new_part.mapkeyName) };
        } else if (macros.new_part && macros.new_part.template) {
          newPartMacro = { template: String(macros.new_part.template) };
        } else {
          newPartMacro = { template: "~ Command \`ProCmdModelNew\`;\\n~ Activate \`new\` \`OK\`;" };
        }

        return {
          newPartMacro,
          commandMacroMap,
          learnedCommandPatterns,
          learnedMacroTemplates
        };
      }

      function downloadRebuildExecution() {
        if (!latestRebuildExecution) {
          setStatus("No rebuild execution result yet.");
          return;
        }
        const blob = new Blob([JSON.stringify(latestRebuildExecution, null, 2)], { type: "application/json;charset=utf-8" });
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = "model_rebuild_execution.json";
        link.click();
        URL.revokeObjectURL(link.href);
      }

      async function executeRebuildFlowToNewModel() {
        if (!latestRebuildFlow) {
          if (latestInspectResult && latestInspectResult.features) {
            renderRebuildFlow(latestInspectResult);
          } else {
            setStatus("No rebuild flow yet, reading model first...");
            await inspectModel();
          }
        }

        if (!latestRebuildFlow || !latestRebuildFlow.commandFlow || latestRebuildFlow.commandFlow.length === 0) {
          setStatus("Rebuild flow is empty, cannot execute.");
          return;
        }

        const state = readFormState();
        const overrideDimensions = buildOverrideDimensionsFromForm(state);
        const overrideByFeature = {};
        if (state.featureId && Object.keys(overrideDimensions).length > 0) {
          overrideByFeature[String(Number(state.featureId))] = overrideDimensions;
        }

        setStatus("Executing rebuild flow and generating new Creo model...");
        try {
          const replayConfig = buildReplayConfigFromRunnerConfig();
          const result = await callCreoJson("codexExecuteRebuildFlow(" + JSON.stringify({
            mode: "command_synth",
            newModelName: state.newModelName,
            saveModel: state.saveNewModel,
            logicalDimensions: state.requestedDimensions,
            flow: latestRebuildFlow,
            overrideDimensionsByFeature: overrideByFeature,
            macroReplay: replayConfig
          }) + ")");

          if (result && result.__parseError) {
            setStatus("Execute parse failed: " + result.__parseError + ", raw=" + result.__raw);
            return;
          }

          latestRebuildExecution = result;
          rebuildExecViewEl.textContent = JSON.stringify(result, null, 2);

          if (!result || result.ok === false) {
            const summary = result && result.replaySummary ? result.replaySummary : {};
            setStatus(
              "Rebuild execution failed: " + (result && result.error ? result.error : "unknown error") +
              ", createdSteps=" + String(summary.createdSteps || 0) +
              ", skippedSystem=" + String(summary.skippedSystemSteps || 0) +
              ", unsupported=" + String(summary.unsupportedSteps || 0) +
              ", errorSteps=" + String(summary.errorSteps || 0)
            );
            return;
          }

          const target = result.targetModel && result.targetModel.fileName ? result.targetModel.fileName : "unknown";
          const summary = result.replaySummary || {};
          const fallback = result.fallback && result.fallback.triggered ? result.fallback : null;
          const modeLabel = result.executionMode ? String(result.executionMode) : "unknown_mode";
          const createdLabel = (typeof summary.createdSteps === "number")
            ? (String(summary.createdSteps) + "/" + String(summary.totalSteps || 0))
            : "n/a";
          const skippedLabel = (typeof summary.skippedSystemSteps === "number")
            ? String(summary.skippedSystemSteps)
            : "n/a";
          const unsupportedLabel = (typeof summary.unsupportedSteps === "number")
            ? String(summary.unsupportedSteps)
            : "n/a";
          setStatus(
            "Rebuild execution completed. New model=" + target +
            ", mode=" + modeLabel +
            ", createdSteps=" + createdLabel +
            ", appliedSteps=" + String(summary.appliedSteps || 0) +
            ", skippedSystem=" + skippedLabel +
            ", unsupported=" + unsupportedLabel +
            (fallback ? ", fallback=copy_rebuild(auto)" : "")
          );
        } catch (error) {
          setStatus("Execute rebuild failed: " + error);
        }
      }

      function buildLearnedTemplate(featureData) {
        const state = readFormState();
        const dimensions = featureData.feature.dimensions || [];
        const semanticBindings = {};

        Object.keys(state.dimensionBindings).forEach((logicalName) => {
          const symbol = state.dimensionBindings[logicalName];
          if (!symbol) {
            return;
          }
          const found = dimensions.find((dim) => String(dim.symbol || "").toLowerCase() === symbol.toLowerCase());
          semanticBindings[logicalName] = {
            symbol,
            dimensionId: found ? found.id : "",
            currentValue: found ? found.value : null
          };
        });

        return {
          learnedAt: new Date().toISOString(),
          sourcePrompt: state.prompt,
          shape: state.shape,
          model: featureData.model,
          feature: featureData.feature,
          semanticBindings,
          naturalLanguageContract: state.shape === "block"
            ? ["width", "depth", "height"]
            : ["diameter", "height"]
        };
      }

      function renderLearnedTemplate(template) {
        learnedTemplate = template;
        templateViewEl.textContent = JSON.stringify(template, null, 2);
      }

      function downloadLearnedTemplate() {
        if (!learnedTemplate) {
          setStatus("还没有学习结果，先点“学习当前特征”。");
          return;
        }
        const blob = new Blob([JSON.stringify(learnedTemplate, null, 2)], { type: "application/json;charset=utf-8" });
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = "learned_template.json";
        link.click();
        URL.revokeObjectURL(link.href);
      }

      function fillFromBootstrap() {
        const shape = bootstrap.intent.shapeRequest.shape;
        const binding = getActiveBinding(shape);
        promptEl.value = bootstrap.intent.sourcePrompt;
        shapeEl.value = shape;

        if (shape === "block") {
          widthEl.value = bootstrap.intent.shapeRequest.width || "";
          depthEl.value = bootstrap.intent.shapeRequest.depth || "";
          heightEl.value = bootstrap.intent.shapeRequest.height || "";
          widthSymbolEl.value = (binding.dimensions && binding.dimensions.width) || "";
          depthSymbolEl.value = (binding.dimensions && binding.dimensions.depth) || "";
          heightSymbolEl.value = (binding.dimensions && binding.dimensions.height) || "";
        } else {
          diameterEl.value = bootstrap.intent.shapeRequest.diameter || "";
          cylHeightEl.value = bootstrap.intent.shapeRequest.height || "";
          diameterSymbolEl.value = (binding.dimensions && binding.dimensions.diameter) || "";
          cylHeightSymbolEl.value = (binding.dimensions && binding.dimensions.height) || "";
        }

        featureIdEl.value = binding.featureId || "";
        featureNameEl.value = binding.featureName || "";
        newModelNameEl.value = String(bootstrap.intent.partName || "nl_part") + "_rebuild";
        saveNewModelEl.value = "yes";
        updateShapeFields();
        refreshPlan();
        templateViewEl.textContent = JSON.stringify({
          message: "选择一个样板特征并填写语义尺寸绑定后，点击“学习当前特征”。"
        }, null, 2);
        commandViewEl.textContent = JSON.stringify({
          message: "点击“读取当前模型”后自动生成模型树命令识别结果。"
        }, null, 2);
        rebuildViewEl.textContent = JSON.stringify({
          message: "读取模型后自动生成正向重建命令流。"
        }, null, 2);
        rebuildExecViewEl.textContent = JSON.stringify({
          message: "Run 'Execute rebuild flow to new model' to create a new Creo model."
        }, null, 2);
      }

      function renderFeatures(data) {
        featuresEl.innerHTML = "";
        if (!data || !data.features || data.features.length === 0) {
          featuresEl.innerHTML = "<p>没有读到特征。先在 Creo 中打开一个模板零件，再点“读取当前模型”。</p>";
          return;
        }

        data.features.forEach((feature) => {
          const card = document.createElement("article");
          card.className = "feature";
          const candidates = (feature.commandCandidates && feature.commandCandidates.length > 0)
            ? feature.commandCandidates
            : ["UNKNOWN_COMMAND"];
          const rows = (feature.dimensions || []).map((dim) => {
            return "<tr>" +
              "<td><code>" + String(dim.id || "") + "</code></td>" +
              "<td><code>" + String(dim.symbol || "") + "</code></td>" +
              "<td>" + String(dim.value || "") + "</td>" +
              "</tr>";
          }).join("");

          card.innerHTML =
            "<h3>" + (feature.name || "未命名特征") + "</h3>" +
            "<div class='meta'>ID: <code>" + feature.id + "</code> | Type: " + (feature.type || "-") + " | SubType: " + (feature.subType || "-") + " | Command: <code>" + candidates[0] + "</code></div>" +
            "<table>" +
            "<thead><tr><th>尺寸 ID</th><th>尺寸名</th><th>当前值</th></tr></thead>" +
            "<tbody>" + rows + "</tbody>" +
            "</table>" +
            "<div class='actions'>" +
            "<button class='ghost' data-feature-id='" + feature.id + "' data-feature-name='" + (feature.name || "") + "'>选为目标</button>" +
            "</div>";
          featuresEl.appendChild(card);
        });

        featuresEl.querySelectorAll("button[data-feature-id]").forEach((button) => {
          button.addEventListener("click", () => {
            featureIdEl.value = button.getAttribute("data-feature-id") || "";
            featureNameEl.value = button.getAttribute("data-feature-name") || "";
            refreshPlan();
            setStatus("已选中目标特征，可以继续填写尺寸绑定名。");
          });
        });
      }

      async function inspectModel() {
        setStatus("Reading active model features...");
        try {
          const result = await callCreoJson("codexInspectActiveModel()");

          if (result && result.__parseError) {
            setStatus("Read parse failed: " + result.__parseError + ", raw=" + result.__raw);
            return;
          }

          latestInspectResult = result;
          renderFeatures(result);
          if (result && !result.error && result.features) {
            renderCommandReport(result);
            renderRebuildFlow(result);
          }
          if (result && result.error) {
            setStatus(result.error);
          } else {
            const count = result && typeof result.featureCount === "number" ? result.featureCount : 0;
            const mode = result && result.readMethod ? result.readMethod : "unknown";
            if (count === 0) {
              const log = result && result.readLog ? JSON.stringify(result.readLog) : "no-read-log";
              setStatus("Read completed but no features. featureCount=0, readMethod=" + mode + ", readLog=" + log);
            } else {
              setStatus("Read completed. featureCount=" + count + ", readMethod=" + mode);
            }
          }
        } catch (error) {
          setStatus("Read failed: " + error);
        }
      }

      async function applyTemplateDimensions() {
        const state = readFormState();
        const assignments = {};

        Object.keys(state.dimensionBindings).forEach((logicalName) => {
          const symbol = state.dimensionBindings[logicalName];
          const value = state.requestedDimensions[logicalName];
          if (symbol && value != null && !Number.isNaN(value)) {
            assignments[logicalName] = { symbol, value };
          }
        });

        if (!state.featureId) {
          setStatus("请先选择或填写目标特征 ID。");
          return;
        }

        setStatus("正在写入尺寸并触发 Creo 再生...");
        try {
          const result = await callCreoJson("codexApplyTemplateDimensions(" + JSON.stringify({
            featureId: Number(state.featureId),
            assignments
          }) + ")");
          if (result && result.__parseError) {
            setStatus("Apply parse failed: " + result.__parseError + ", raw=" + result.__raw);
            return;
          }
          setStatus(JSON.stringify(result, null, 2));
        } catch (error) {
          setStatus("写入失败: " + error);
        }
      }

      async function learnTemplate() {
        const state = readFormState();
        if (!state.featureId) {
          setStatus("请先选择目标特征，再执行学习。");
          return;
        }

        setStatus("正在从当前 Creo 零件读取特征并生成模板...");
        try {
          const result = await callCreoJson("codexLearnFeatureTemplate(" + JSON.stringify({
            featureId: Number(state.featureId)
          }) + ")");
          if (result && result.__parseError) {
            setStatus("Learn parse failed: " + result.__parseError + ", raw=" + result.__raw);
            return;
          }
          if (!result || result.ok === false || result.error) {
            setStatus(result && result.error ? result.error : "模板学习失败。");
            return;
          }
          renderLearnedTemplate(buildLearnedTemplate(result));
          setStatus("模板学习完成。现在可以导出 learned_template.json。");
        } catch (error) {
          setStatus("模板学习失败: " + error);
        }
      }

      async function runNewPartMacro() {
        const macro = (bootstrap.config.macros && bootstrap.config.macros.new_part && bootstrap.config.macros.new_part.template) || "";
        if (!macro.trim()) {
          setStatus("没有找到 new_part 宏配置。");
          return;
        }

        setStatus("正在发送 new_part 宏到 Creo...");
        try {
          await CreoJS.$CALL("codexRunMacro(" + JSON.stringify(macro) + ")");
          setStatus("已发送 new_part 宏。");
        } catch (error) {
          setStatus("宏执行失败: " + error);
        }
      }

      shapeEl.addEventListener("change", () => {
        const nextBinding = getActiveBinding(shapeEl.value);
        updateShapeFields();
        featureIdEl.value = nextBinding.featureId || "";
        featureNameEl.value = nextBinding.featureName || "";
        if (shapeEl.value === "block") {
          widthSymbolEl.value = (nextBinding.dimensions && nextBinding.dimensions.width) || "";
          depthSymbolEl.value = (nextBinding.dimensions && nextBinding.dimensions.depth) || "";
          heightSymbolEl.value = (nextBinding.dimensions && nextBinding.dimensions.height) || "";
        } else {
          diameterSymbolEl.value = (nextBinding.dimensions && nextBinding.dimensions.diameter) || "";
          cylHeightSymbolEl.value = (nextBinding.dimensions && nextBinding.dimensions.height) || "";
        }
        refreshPlan();
      });

      [
        promptEl,
        widthEl,
        depthEl,
        heightEl,
        diameterEl,
        cylHeightEl,
        featureIdEl,
        featureNameEl,
        newModelNameEl,
        widthSymbolEl,
        depthSymbolEl,
        heightSymbolEl,
        diameterSymbolEl,
        cylHeightSymbolEl
      ].forEach((el) => el.addEventListener("input", refreshPlan));
      saveNewModelEl.addEventListener("change", refreshPlan);

      document.getElementById("inspectBtn").addEventListener("click", inspectModel);
      document.getElementById("applyBtn").addEventListener("click", applyTemplateDimensions);
      document.getElementById("learnBtn").addEventListener("click", learnTemplate);
      document.getElementById("planBtn").addEventListener("click", refreshPlan);
      document.getElementById("macroBtn").addEventListener("click", runNewPartMacro);
      document.getElementById("executeRebuildBtn").addEventListener("click", executeRebuildFlowToNewModel);
      document.getElementById("downloadTemplateBtn").addEventListener("click", downloadLearnedTemplate);
      document.getElementById("downloadCommandsBtn").addEventListener("click", downloadCommandReport);
      document.getElementById("downloadRebuildBtn").addEventListener("click", downloadRebuildFlow);
      document.getElementById("downloadRebuildExecBtn").addEventListener("click", downloadRebuildExecution);

      fillFromBootstrap();
    </script>
  </body>
</html>`;
}

function main() {
  const args = parseArgs(process.argv);
  const prompt = args.prompt || "创建一个100x50x20的长方体";
  const config = ensureConfigFile();
  const intent = parsePrompt(prompt);
  const executionPlan = buildExecutionPlan(intent, config);

  fs.mkdirSync(args.outDir, { recursive: true });
  fs.writeFileSync(path.join(args.outDir, "intent.json"), JSON.stringify(intent, null, 2), "utf8");
  fs.writeFileSync(path.join(args.outDir, "execution_plan.json"), JSON.stringify(executionPlan, null, 2), "utf8");
  fs.writeFileSync(path.join(args.outDir, "creo_runner.html"), buildRunnerHtml(intent, executionPlan, config), "utf8");

  console.log(`Generated Creo parameter driver in ${args.outDir}`);
}

main();
