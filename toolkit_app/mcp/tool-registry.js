"use strict";

const { z } = require("zod");
const {
  ACTIONS_FILE,
  formatActionLine,
  writeActionLines,
  readDebugTail
} = require("./queue-adapter.js");
const { generateProfileJsonFromPrompt } = require("./profile-llm.js");

function buildQueuedResult(toolName, lines, extra) {
  const output = {
    tool: toolName,
    actionsFile: ACTIONS_FILE,
    actionLines: lines,
    note: "The queue is ready. In Creo, run `Codex -> Execute Pending Job` to execute it.",
    lastDebugTail: readDebugTail(40),
    ...extra
  };

  return {
    content: [
      {
        type: "text",
        text: JSON.stringify(output, null, 2)
      }
    ],
    structuredContent: output
  };
}

function queueSingleAction(toolName, action, params, summary) {
  const line = formatActionLine(action, params);
  writeActionLines([line], summary);
  return buildQueuedResult(toolName, [line], { canonicalAction: action });
}

function queueMultipleActions(toolName, actions, summary, extra) {
  const lines = actions.map(({ action, params }) => formatActionLine(action, params));
  writeActionLines(lines, summary);
  return buildQueuedResult(toolName, lines, extra || {});
}

function getCoreCreoToolDefinitions() {
  return {
    create_plane_offset_datum_plane: {
      title: "Create Plane Offset Datum Plane",
      description:
        "Queue a Creo TOOLKIT action that creates a datum plane by offsetting from a reference plane along its normal. Official basis: UgDatumCreate.c.",
      inputSchema: z.object({
        reference: z.string().min(1).describe("Reference plane name, for example FRONT or a user-created datum plane."),
        offset: z.number().describe("Offset distance along the reference plane normal."),
        mode: z.literal("plane").optional().describe("Kept for compatibility. Defaults to plane.")
      }),
      run: ({ reference, offset }) =>
        queueSingleAction(
          "create_plane_offset_datum_plane",
          "create_plane_offset_datum_plane",
          {
            reference,
            offset: Number(offset).toFixed(3)
          },
          `Queued plane-offset datum plane from ${reference} with offset ${Number(offset).toFixed(3)}`
        )
    },
    create_origin_datum_plane: {
      title: "Create Origin Datum Plane",
      description:
        "Queue a Creo TOOLKIT action that creates a datum plane from the default coordinate system direction. Official basis: TestDtmPln.c.",
      inputSchema: z.object({
        axis: z.enum(["FRONT", "TOP", "RIGHT"]).describe("Default axis family to use for the csys-offset plane."),
        offset: z.number().describe("Offset distance from the default coordinate system plane.")
      }),
      run: ({ axis, offset }) =>
        queueSingleAction(
          "create_origin_datum_plane",
          "create_origin_datum_plane",
          {
            axis,
            offset: Number(offset).toFixed(3)
          },
          `Queued origin/csys datum plane on ${axis} with offset ${Number(offset).toFixed(3)}`
        )
    },
    create_equation_curve: {
      title: "Create Equation Curve",
      description:
        "Queue a Creo TOOLKIT action that creates a datum curve from a parameter equation. Official basis: ProDtmCrv.h, ProElement.h.",
      inputSchema: z.object({
        name: z.string().min(1).optional().describe("Feature name for the datum curve."),
        csys: z.string().min(1).optional().describe("Reference coordinate system name. Defaults to PRT_CSYS_DEF."),
        radius: z.number().describe("Helix radius R."),
        length: z.number().describe("Axial length L."),
        pitch: z.number().describe("Pitch p."),
        param_min: z.number().optional().describe("Parameter minimum. Defaults to 0.0."),
        param_max: z.number().optional().describe("Parameter maximum. Defaults to 1.0.")
      }),
      run: ({ name, csys, radius, length, pitch, param_min, param_max }) =>
        queueSingleAction(
          "create_equation_curve",
          "create_equation_curve",
          {
            ...(name ? { name } : {}),
            ...(csys ? { csys } : {}),
            radius: Number(radius).toFixed(3),
            length: Number(length).toFixed(3),
            pitch: Number(pitch).toFixed(3),
            param_min: Number(param_min ?? 0).toFixed(3),
            param_max: Number(param_max ?? 1).toFixed(3)
          },
          `Queued equation curve${name ? ` ${name}` : ""} with R=${Number(radius).toFixed(3)} L=${Number(length).toFixed(3)} p=${Number(pitch).toFixed(3)}`
        )
    },
    create_plane_sketch_extrude: {
      title: "Create Plane Sketch Extrude",
      description:
        "Queue a sketch-first extrude on newly created datum planes. Current stable profile is rectangle. Official basis: UgDatumCreate.c, TestDtmPln.c, UgSktFirstFeatureCreate.c, SketchFeatureCreate.c.",
      inputSchema: z.object({
        profile: z.literal("rectangle").default("rectangle").describe("Stable profile type. Current MCP surface exposes rectangle only."),
        reference: z.string().min(1).describe("Placement reference plane name."),
        offset: z.number().describe("Placement plane offset."),
        orient_reference: z.string().min(1).describe("Orientation reference plane name."),
        orient_offset: z.number().describe("Orientation plane offset."),
        length: z.number().positive().describe("Rectangle length."),
        width: z.number().positive().describe("Rectangle width."),
        height: z.number().positive().describe("Extrude depth.")
      }),
      run: ({ profile, reference, offset, orient_reference, orient_offset, length, width, height }) =>
        queueSingleAction(
          "create_plane_sketch_extrude",
          "create_plane_sketch_extrude",
          {
            profile,
            reference,
            offset: Number(offset).toFixed(3),
            orient_reference,
            orient_offset: Number(orient_offset).toFixed(3),
            length: Number(length).toFixed(3),
            width: Number(width).toFixed(3),
            height: Number(height).toFixed(3)
          },
          `Queued ${profile} sketch-first extrude on ${reference}/${orient_reference}`
        )
    },
    create_plane_sketch_extrude_cut_json: {
      title: "Create Plane Sketch Extrude Cut From Profile JSON",
      description:
        "Queue a sketch-first blind extrude cut on a newly created datum plane, using an external brep-2d.v1 profile JSON file. Official basis: UgDatumCreate.c, TestDtmPln.c, SketchFeatureCreate.c, UgSktExtrusionCut.c.",
      inputSchema: z.object({
        reference: z.string().min(1).describe("Placement reference plane name."),
        offset: z.number().describe("Placement plane offset."),
        orient_reference: z.string().min(1).describe("Orientation reference plane name."),
        orient_offset: z.number().describe("Orientation plane offset."),
        height: z.number().positive().describe("Blind cut depth."),
        profile_json_file: z.string().min(1).describe("Absolute path to the profile JSON file."),
        direction: z.enum(["side_one", "side_two"]).optional().describe("Optional cut depth direction override. Use when the face-specific inward direction must be forced."),
        material_side: z.enum(["side_one", "side_two"]).optional().describe("Optional closed-sketch region override. Default stays on the interior side of the closed sketch.")
      }),
      run: ({ reference, offset, orient_reference, orient_offset, height, profile_json_file, direction, material_side }) =>
        queueSingleAction(
          "create_plane_sketch_extrude_cut_json",
          "create_plane_sketch_extrude_cut_json",
          {
            reference,
            offset: Number(offset).toFixed(3),
            orient_reference,
            orient_offset: Number(orient_offset).toFixed(3),
            height: Number(height).toFixed(3),
            profile_json_file,
            ...(direction ? { direction } : {}),
            ...(material_side ? { material_side } : {})
          },
          `Queued profile-json sketch-first cut on ${reference}/${orient_reference}`
        )
    },
    create_primary_round: {
      title: "Create Primary Round",
      description:
        "Queue a primary edge-round feature. Official basis: UgEdgeRoundCreate.c, UgRoundTemplate.c, tkuse_Creo10000 round rules.",
      inputSchema: z.object({
        radius: z.number().positive().describe("Constant round radius.")
      }),
      run: ({ radius }) =>
        queueSingleAction(
          "create_primary_round",
          "create_primary_round",
          {
            radius: Number(radius).toFixed(3)
          },
          `Queued primary round with radius ${Number(radius).toFixed(3)}`
        )
    },
    create_secondary_round: {
      title: "Create Secondary Round",
      description:
        "Queue an additional edge-round pass using the same validated round pipeline. Official basis: UgEdgeRoundCreate.c, UgRoundTemplate.c, tkuse_Creo10000 round rules.",
      inputSchema: z.object({
        radius: z.number().positive().describe("Constant round radius.")
      }),
      run: ({ radius }) =>
        queueSingleAction(
          "create_secondary_round",
          "create_secondary_round",
          {
            radius: Number(radius).toFixed(3)
          },
          `Queued secondary round with radius ${Number(radius).toFixed(3)}`
        )
    },
    generate_profile_json_from_prompt: {
      title: "Generate Profile JSON From Prompt",
      description:
        "Use a configured LLM to convert natural language into a brep-2d.v1 profile JSON file for later Creo execution.",
      inputSchema: z.object({
        prompt: z.string().min(1).describe("Natural-language description of the 2D sketch profile."),
        output_file: z.string().optional().describe("Optional absolute path for the generated profile JSON file.")
      }),
      run: async ({ prompt, output_file }) => {
        const generated = await generateProfileJsonFromPrompt(prompt, output_file);
        return {
          content: [
            {
              type: "text",
              text: JSON.stringify(
                {
                  tool: "generate_profile_json_from_prompt",
                  ...generated
                },
                null,
                2
              )
            }
          ],
          structuredContent: {
            tool: "generate_profile_json_from_prompt",
            ...generated
          }
        };
      }
    },
    create_plane_sketch_extrude_from_prompt: {
      title: "Create Plane Sketch Extrude From Prompt",
      description:
        "Use a configured LLM to generate brep-2d.v1 profile JSON from natural language, then queue a Creo plane sketch extrude JSON action.",
      inputSchema: z.object({
        prompt: z.string().min(1).describe("Natural-language description of the 2D sketch profile."),
        reference: z.string().min(1).describe("Placement reference plane name."),
        offset: z.number().describe("Placement plane offset."),
        orient_reference: z.string().min(1).describe("Orientation reference plane name."),
        orient_offset: z.number().describe("Orientation plane offset."),
        height: z.number().positive().describe("Extrude depth."),
        output_file: z.string().optional().describe("Optional absolute path for the generated profile JSON file.")
      }),
      run: async ({ prompt, reference, offset, orient_reference, orient_offset, height, output_file }) => {
        const generated = await generateProfileJsonFromPrompt(prompt, output_file);
        return queueMultipleActions(
          "create_plane_sketch_extrude_from_prompt",
          [
            {
              action: "create_plane_sketch_extrude_json",
              params: {
                reference,
                offset: Number(offset).toFixed(3),
                orient_reference,
                orient_offset: Number(orient_offset).toFixed(3),
                height: Number(height).toFixed(3),
                profile_json_file: generated.outputFile
              }
            }
          ],
          `Queued profile-json extrude from prompt on ${reference}/${orient_reference}`,
          {
            canonicalAction: "create_plane_sketch_extrude_json",
            generatedProfileFile: generated.outputFile,
            generatedProfile: generated.profile
          }
        );
      }
    }
  };
}

function registerCoreCreoTools(server) {
  const definitions = getCoreCreoToolDefinitions();
  for (const [name, definition] of Object.entries(definitions)) {
    server.registerTool(
      name,
      {
        title: definition.title,
        description: definition.description,
        inputSchema: definition.inputSchema.shape
      },
      async (args) => definition.run(args)
    );
  }
}

module.exports = {
  registerCoreCreoTools,
  getCoreCreoToolDefinitions
};
