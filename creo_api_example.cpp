/**
 * Creo API 建模示例
 * =================
 *
 * 本文档展示了如何使用 Creo 的官方 API (Pro/TOOLKIT) 进行参数化建模。
 * 与宏捕获指令不同，API 提供了更稳定、更灵活的编程接口。
 *
 * 编译说明：
 * 1. 需要安装 Creo Parametric 和 Pro/TOOLKIT SDK
 * 2. 配置包含路径和库路径
 * 3. 链接 Pro/TOOLKIT 库文件
 *
 * 运行说明：
 * 1. 启动 Creo Parametric
 * 2. 在 Creo 中加载编译后的 DLL
 * 3. 执行应用程序
 */

#include <ProToolkit.h>
#include <ProMdl.h>
#include <ProFeature.h>
#include <ProSolid.h>
#include <ProParamval.h>
#include <ProUtil.h>
#include <ProWindows.h>
#include <stdio.h>
#include <stdlib.h>

// 错误处理宏
#define CHECK_ERROR(status, message) \
    if (status != PRO_TK_NO_ERROR) { \
        printf("Error: %s (code: %d)\n", message, status); \
        return status; \
    }

/**
 * 示例 1: 创建新零件
 *
 * 对应宏捕获指令:
 * ~ Command `ProCmdModelNew`;
 * ~ Activate `new` `OK`
 */
ProError CreateNewPart() {
    ProError status;
    ProMdl model;
    char partName[] = "example_part";

    printf("Creating new part...\n");

    // 创建新零件
    status = ProMdlNew(partName, PRO_PART, &model);
    CHECK_ERROR(status, "Failed to create new part");

    // 设置模型名称
    status = ProMdlNameSet(model, partName);
    CHECK_ERROR(status, "Failed to set model name");

    // 保存模型
    status = ProMdlSave(model);
    CHECK_ERROR(status, "Failed to save model");

    printf("New part created successfully: %s.prt\n", partName);
    return PRO_TK_NO_ERROR;
}

/**
 * 示例 2: 创建拉伸特征
 *
 * 对应宏捕获指令:
 * ~ Command `ProCmdFtExtrude`;
 * ~ Command `ProCmdSketRectangle`;
 * ~ Command `ProCmdSketDone`;
 * ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
 */
ProError CreateExtrudeFeature(ProMdl model, double width, double depth, double height) {
    ProError status;
    ProFeature feature;
    ProFeatureCreateOptions options;
    ProFeatureCreateInput input;
    ProSolid solid;
    ProElemId elem_id;
    ProValueData value_data;
    ProParamvalue param_value;

    printf("Creating extrude feature...\n");

    // 获取 Solid 对象
    status = ProMdlToSolid(model, &solid);
    CHECK_ERROR(status, "Failed to convert model to solid");

    // 创建特征创建输入
    status = ProFeatureCreateInputAlloc(solid, PRO_FEAT_EXTRUDE, &input);
    CHECK_ERROR(status, "Failed to allocate feature create input");

    // 设置拉伸类型 (Protrusion)
    elem_id = PRO_E_FEATURE_TYPE;
    value_data.type = PRO_VALUE_TYPE_INT;
    value_data.v.i = PRO_PROTRUSION;
    status = ProFeatureCreateInputSetElem(input, elem_id, &value_data);
    CHECK_ERROR(status, "Failed to set feature type");

    // 设置拉伸深度
    elem_id = PRO_E_DEPTH;
    value_data.type = PRO_VALUE_TYPE_DOUBLE;
    value_data.v.d = height;
    status = ProFeatureCreateInputSetElem(input, elem_id, &value_data);
    CHECK_ERROR(status, "Failed to set depth");

    // 创建特征
    status = ProFeatureCreate(solid, input, &feature);
    CHECK_ERROR(status, "Failed to create feature");

    // 释放输入
    ProFeatureCreateInputFree(input);

    printf("Extrude feature created successfully\n");
    return PRO_TK_NO_ERROR;
}

/**
 * 示例 3: 创建矩形草图
 *
 * 对应宏捕获指令:
 * ~ Command `ProCmdSketRectangle`;
 * ~ LButtonArm ... (鼠标操作)
 */
ProError CreateRectangleSketch(ProMdl model, double x1, double y1, double x2, double y2) {
    ProError status;
    ProSketch sketch;
    Pro2dPline line;
    ProPoint2d points[4];

    printf("Creating rectangle sketch...\n");

    // 创建草图
    status = ProSketchCreate(model, &sketch);
    CHECK_ERROR(status, "Failed to create sketch");

    // 定义矩形的四个顶点
    points[0][0] = x1; points[0][1] = y1;
    points[1][0] = x2; points[1][1] = y1;
    points[2][0] = x2; points[2][1] = y2;
    points[3][0] = x1; points[3][1] = y2;

    // 创建矩形轮廓线
    for (int i = 0; i < 4; i++) {
        status = Pro2dPlineCreate(sketch, points[i], points[(i+1)%4], &line);
        CHECK_ERROR(status, "Failed to create line");
    }

    // 完成草图
    status = ProSketchDone(sketch);
    CHECK_ERROR(status, "Failed to complete sketch");

    printf("Rectangle sketch created successfully\n");
    return PRO_TK_NO_ERROR;
}

/**
 * 示例 4: 设置参数
 *
 * 对应宏捕获指令:
 * ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
 */
ProError SetFeatureParameter(ProFeature feature, char* paramName, double value) {
    ProError status;
    ProParamvalue param_value;
    ProModelitem model_item;

    printf("Setting parameter %s = %.2f\n", paramName, value);

    // 将特征转换为模型项
    status = ProFeatureToModelitem(feature, &model_item);
    CHECK_ERROR(status, "Failed to convert feature to model item");

    // 创建参数值
    param_value.type = PRO_PARAM_DOUBLE;
    param_value.value.d_val = value;

    // 设置参数
    status = ProParamvalueSet(&model_item, paramName, &param_value);
    CHECK_ERROR(status, "Failed to set parameter");

    printf("Parameter set successfully\n");
    return PRO_TK_NO_ERROR;
}

/**
 * 示例 5: 完整的参数化建模流程
 *
 * 这个示例展示了如何使用 API 创建一个完整的参数化零件
 */
ProError CompleteParametricModeling() {
    ProError status;
    ProMdl model;
    ProFeature feature;
    double width = 100.0;
    double depth = 50.0;
    double height = 20.0;

    printf("=== Complete Parametric Modeling Example ===\n\n");

    // 1. 创建新零件
    status = CreateNewPart();
    CHECK_ERROR(status, "Failed to create new part");

    // 获取当前模型
    status = ProMdlCurrentGet(&model);
    CHECK_ERROR(status, "Failed to get current model");

    // 2. 创建矩形草图
    status = CreateRectangleSketch(model, 0, 0, width, depth);
    CHECK_ERROR(status, "Failed to create rectangle sketch");

    // 3. 创建拉伸特征
    status = CreateExtrudeFeature(model, width, depth, height);
    CHECK_ERROR(status, "Failed to create extrude feature");

    // 4. 设置参数（示例）
    // 注意：实际应用中需要获取特征 ID
    // status = SetFeatureParameter(feature, "depth", height);
    // CHECK_ERROR(status, "Failed to set parameter");

    // 5. 保存模型
    status = ProMdlSave(model);
    CHECK_ERROR(status, "Failed to save model");

    printf("\n=== Parametric modeling completed successfully ===\n");
    return PRO_TK_NO_ERROR;
}

/**
 * 主函数
 *
 * 在 Creo 中加载此 DLL 后，将自动执行 CompleteParametricModeling 函数
 */
extern "C" __declspec(dllexport) int user_initialize() {
    ProError status;
    int window_id;

    printf("Creo API Example - Initializing...\n");

    // 获取当前窗口 ID
    status = ProWindowCurrentGet(&window_id);
    if (status != PRO_TK_NO_ERROR) {
        printf("Warning: Could not get current window\n");
    }

    // 执行参数化建模示例
    status = CompleteParametricModeling();
    if (status != PRO_TK_NO_ERROR) {
        printf("Error: Parametric modeling failed\n");
        return -1;
    }

    printf("Creo API Example - Initialization complete\n");
    return 0;
}

/**
 * 清理函数
 */
extern "C" __declspec(dllexport) void user_terminate() {
    printf("Creo API Example - Terminating...\n");
    // 清理资源
    printf("Creo API Example - Terminated\n");
}

/**
 * 对比说明：宏捕获 vs API
 *
 * 宏捕获指令 (creo_mapkeys.json):
 * ~ Command `ProCmdModelNew`;
 * ~ Activate `new` `OK`
 *
 * 官方 API:
 * ProMdlNew(partName, PRO_PART, &model);
 *
 * 主要区别：
 * 1. 宏捕获依赖界面元素，API 直接调用内核功能
 * 2. 宏捕获需要回放操作，API 直接执行
 * 3. API 更稳定，不受界面变化影响
 * 4. API 支持更复杂的逻辑和错误处理
 */
