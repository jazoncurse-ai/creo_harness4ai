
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
          sourceSeed = String(sourceModel.FileName || "").toLowerCase().replace(/\.[^.]+$/, "");
        }
        var fallback = sourceSeed ? (sourceSeed + "_rebuilt") : "nl_rebuilt";
        var name = String(rawName || "").toLowerCase().replace(/\.[^.]+$/, "");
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
        return String(template || "").replace(/{([^{}]+)}/g, function (_all, tokenName) {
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
          lines.push("~ Command `" + cmd + "`;");
        });

        if (hasExtrude) {
          lines.push("~ Command `ProCmdSketDone`;");
          lines.push("~ Update `main_dlg_cur` `mod_dim_emb` `" + String(primaryDim) + "`;");
          lines.push("~ Activate `main_dlg_cur` `mod_dim_emb`;");
        }
        lines.push("~ Activate `main_dlg_cur` `dashInst0.Done`;");
        return lines.join("\n");
      }

      function codexNormalizeLearnedMacroTemplate(templateText) {
        var lines = String(templateText || "").split(/\r?\n/);
        var cleaned = [];
        lines.forEach(function (rawLine) {
          var line = String(rawLine || "");
          if (!line.trim()) return;
          if (line.indexOf("PHTLeft.AssyTree") >= 0) return;
          cleaned.push(line);
        });
        return cleaned.join("\n");
      }

      function codexTryCancelDashboard() {
        try {
          codexRunMacro("~ Activate `main_dlg_cur` `dashInst0.Cancel`;");
        } catch (ignore) {}
      }

      function codexBuildExtrudeFallbackCandidates(primaryDim) {
        var out = [];
        out.push(
          "~ Command `ProCmdFtExtrude`;\n" +
          "~ Command `ProCmdSketRectangle` 1;\n" +
          "~ LButtonArm `main_dlg_cur` `proe_win` 9 480 434 0 1 1618 924 1920 1200 776560;\n" +
          "~ LButtonDisarm `main_dlg_cur` `proe_win` 9 480 434 0 0 1618 924 1920 1200 776650;\n" +
          "~ LButtonArm `main_dlg_cur` `proe_win` 9 558 474 0 1 1618 924 1920 1200 777064;\n" +
          "~ LButtonDisarm `main_dlg_cur` `proe_win` 9 558 474 0 0 1618 896 1920 1200 777475;\n" +
          "~ Command `ProCmdSketDone`;\n" +
          "~ Update `main_dlg_cur` `mod_dim_emb` `" + String(primaryDim) + "`;\n" +
          "~ Activate `main_dlg_cur` `mod_dim_emb`;\n" +
          "~ Activate `main_dlg_cur` `dashInst0.Done`;"
        );
        out.push(
          "~ Command `ProCmdFtExtrude`;\n" +
          "~ Command `ProCmdSketDone`;\n" +
          "~ Update `main_dlg_cur` `mod_dim_emb` `" + String(primaryDim) + "`;\n" +
          "~ Activate `main_dlg_cur` `mod_dim_emb`;\n" +
          "~ Activate `main_dlg_cur` `dashInst0.Done`;"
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
          return "~ Command `ProCmdFtExtrude`;\n" +
            "~ Command `ProCmdSketDone`;\n" +
            "~ Update `main_dlg_cur` `mod_dim_emb` `" + String(primaryDim) + "`;\n" +
            "~ Activate `main_dlg_cur` `mod_dim_emb`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdFtRevolve") {
          return "~ Command `ProCmdFtRevolve`;\n" +
            "~ Command `ProCmdSketDone`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdHole") {
          return "~ Command `ProCmdHole`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdRound") {
          return "~ Command `ProCmdRound`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdChamfer") {
          return "~ Command `ProCmdChamfer`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdFeatPattern") {
          return "~ Command `ProCmdFeatPattern`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdFeatMirror") {
          return "~ Command `ProCmdFeatMirror`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdSweep") {
          return "~ Command `ProCmdSweep`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdBlend") {
          return "~ Command `ProCmdBlend`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdShell") {
          return "~ Command `ProCmdShell`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdDraft") {
          return "~ Command `ProCmdDraft`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdRib") {
          return "~ Command `ProCmdRib`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        if (cmd === "ProCmdDatumPlane" || cmd === "ProCmdDatumAxis" || cmd === "ProCmdDatumPoint" || cmd === "ProCmdDatumCsys") {
          return "~ Command `" + cmd + "`;\n" +
            "~ Activate `main_dlg_cur` `dashInst0.Done`;";
        }
        return "";
      }

      function codexExecuteRebuildFlowByMacro(request, sourceModel, session, commandFlow, overrideByFeature) {
        var macroReplay = request && request.macroReplay ? request.macroReplay : {};
        var commandMacroMap = macroReplay.commandMacroMap || {};
        var learnedCommandPatterns = macroReplay.learnedCommandPatterns || {};
        var learnedMacroTemplates = macroReplay.learnedMacroTemplates || {};
        var newPartMacroSpec = macroReplay.newPartMacro || {
          template: "~ Command `ProCmdModelNew`;\n~ Activate `new` `OK`;"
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

        if (n.indexOf("鎷変几") >= 0 || n.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (n.indexOf("鏃嬭浆") >= 0 || n.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (n.indexOf("鍊掑渾瑙?) >= 0 || n.indexOf("鍦嗚") >= 0 || n.indexOf("round") >= 0) add("ProCmdRound");
        if (n.indexOf("鍊掕") >= 0 || n.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (n.indexOf("瀛?) >= 0 || n.indexOf("hole") >= 0) add("ProCmdHole");
        if (n.indexOf("鎵弿") >= 0 || n.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (n.indexOf("娣峰悎") >= 0 || n.indexOf("blend") >= 0) add("ProCmdBlend");
        if (n.indexOf("闃靛垪") >= 0 || n.indexOf("pattern") >= 0 || n.indexOf("澶嶅埗") >= 0) add("ProCmdFeatPattern");
        if (n.indexOf("闀滃儚") >= 0 || n.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (n.indexOf("鍩哄噯闈?) >= 0) add("ProCmdDatumPlane");
        if (n.indexOf("鍩哄噯杞?) >= 0) add("ProCmdDatumAxis");
        if (n.indexOf("鍧愭爣绯?) >= 0 || n.indexOf("csys") >= 0) add("ProCmdDatumCsys");

        */
        /*
        if (n.indexOf("鎷変几") >= 0 || n.indexOf("extrude") >= 0) add("ProCmdFtExtrude");
        if (n.indexOf("鏃嬭浆") >= 0 || n.indexOf("revolve") >= 0) add("ProCmdFtRevolve");
        if (n.indexOf("鍊掑渾瑙?) >= 0 || n.indexOf("鍦嗚") >= 0 || n.indexOf("round") >= 0) add("ProCmdRound");
        if (n.indexOf("鍊掕") >= 0 || n.indexOf("chamfer") >= 0) add("ProCmdChamfer");
        if (n.indexOf("瀛?) >= 0 || n.indexOf("hole") >= 0) add("ProCmdHole");
        if (n.indexOf("鎵弿") >= 0 || n.indexOf("sweep") >= 0) add("ProCmdSweep");
        if (n.indexOf("娣峰悎") >= 0 || n.indexOf("blend") >= 0) add("ProCmdBlend");
        if (n.indexOf("闃靛垪") >= 0 || n.indexOf("pattern") >= 0 || n.indexOf("澶嶅埗") >= 0) add("ProCmdFeatPattern");
        if (n.indexOf("闀滃儚") >= 0 || n.indexOf("mirror") >= 0) add("ProCmdFeatMirror");
        if (n.indexOf("鍩哄噯闈?) >= 0) add("ProCmdDatumPlane");
        if (n.indexOf("鍩哄噯杞?) >= 0) add("ProCmdDatumAxis");
        if (n.indexOf("鍧愭爣绯?) >= 0 || n.indexOf("csys") >= 0) add("ProCmdDatumCsys");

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
    
