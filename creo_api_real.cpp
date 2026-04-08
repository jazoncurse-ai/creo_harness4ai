/**
 * 真实的 Creo API 建模示例 (C++ Pro/TOOLKIT)
 * ==========================================
 *
 * 这个示例使用 Creo 的官方 API (Pro/TOOLKIT) 来创建真实的 3D 模型。
 * 编译后需要在 Creo 中加载并执行。
 *
 * 编译说明:
 * 1. 需要安装 Creo Parametric 和 Pro/TOOLKIT SDK
 * 2. 配置包含路径: C:\PTC\Creo 10.0.0.0\Common Files\protoolkit\includes
 * 3. 配置库路径: C:\PTC\Creo 10.0.0.0\Common Files\protoolkit\i486_nt\obj
 * 4. 链接库: protoolkit.lib, wsock32.lib, mpr.lib
 *
 * 运行说明:
 * 1. 编译生成 DLL 文件
 * 2. 在 Creo 中加载 DLL (工具 → 辅助应用程序 → 加载)
 * 3. 执行应用程序
 */

#include <ProToolkit.h>
#include <ProMdl.h>
#include <ProFeature.h>
#include <ProSolid.h>
#include <ProParamval.h>
#include <ProUtil.h>
#include <ProWindows.h>
#include <ProElement.h>
#include <ProEdgew.h>
#include <ProSurface.h>
#include <ProGeomitem.h>
#include <ProCurve.h>
#include <ProPoint.h>
#include <ProVector.h>
#include <ProFem.h>
#include <ProDrawing.h>
#include <ProAsmcomp.h>
#include <ProPattern.h>
#include <ProSim.h>
#include <ProNote.h>
#include <ProLayer.h>
#include <ProDtm.h>
#include <ProAdvSec.h>
#include <ProUICmd.h>
#include <ProMenuBar.h>
#include <ProMessage.h>
#include <ProNotify.h>
#include <ProRelSet.h>
#include <ProSecprof.h>
#include <ProSf.h>
#include <ProSim.h>
#include <ProSolid.h>
#include <ProSurface.h>
#include <ProTool.h>
#include <ProUICmd.h>
#include <ProUtil.h>
#include <ProWindows.h>
#include <ProWstring.h>
#include <ProAxis.h>
#include <ProCable.h>
#include <ProCablePro.h>
#include <ProCableUtil.h>
#include <ProCableGeom.h>
#include <ProCableSim.h>
#include <ProCableNote.h>
#include <ProCableLayer.h>
#include <ProCableDtm.h>
#include <ProCableAdvSec.h>
#include <ProCableUICmd.h>
#include <ProCableMenuBar.h>
#include <ProCableMessage.h>
#include <ProCableNotify.h>
#include <ProCableRelSet.h>
#include <ProCableSecprof.h>
#include <ProCableSf.h>
#include <ProCableSim.h>
#include <ProCableSolid.h>
#include <ProCableSurface.h>
#include <ProCableTool.h>
#include <ProCableUICmd.h>
#include <ProCableUtil.h>
#include <ProCableWindows.h>
#include <ProCableWstring.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
ProError CreateNewPart(const char* partName) {
    ProError status;
    ProMdl model;

    printf("Creating new part: %s\n", partName);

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
    ProFeatureCreateInput input;
    ProSolid solid;
    ProElement elem_tree, elem_feature, elem_depth;
    ProValueData value_data;
    ProParamvalue param_value;
    ProModelitem model_item;

    printf("Creating extrude feature: width=%.2f, depth=%.2f, height=%.2f\n", width, depth, height);

    // 获取 Solid 对象
    status = ProMdlToSolid(model, &solid);
    CHECK_ERROR(status, "Failed to convert model to solid");

    // 创建特征元素树
    status = ProElementAlloc(PRO_E_FEATURE_TREE, &elem_tree);
    CHECK_ERROR(status, "Failed to allocate element tree");

    // 设置特征类型为拉伸
    status = ProElementAlloc(PRO_E_FEATURE_TYPE, &elem_feature);
    CHECK_ERROR(status, "Failed to allocate feature type element");

    value_data.type = PRO_VALUE_TYPE_INT;
    value_data.v.i = PRO_EXTRUDE;
    status = ProElementSetValue(elem_feature, &value_data);
    CHECK_ERROR(status, "Failed to set feature type");

    // 设置拉伸深度
    status = ProElementAlloc(PRO_E_DEPTH, &elem_depth);
    CHECK_ERROR(status, "Failed to allocate depth element");

    value_data.type = PRO_VALUE_TYPE_DOUBLE;
    value_data.v.d = height;
    status = ProElementSetValue(elem_depth, &value_data);
    CHECK_ERROR(status, "Failed to set depth value");

    // 添加元素到树
    status = ProElementAddElem(elem_tree, elem_feature);
    CHECK_ERROR(status, "Failed to add feature element");

    status = ProElementAddElem(elem_tree, elem_depth);
    CHECK_ERROR(status, "Failed to add depth element");

    // 创建特征
    status = ProFeatureCreate(solid, elem_tree, &feature);
    CHECK_ERROR(status, "Failed to create feature");

    // 释放元素
    ProElementFree(elem_tree);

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

    printf("Creating rectangle sketch: (%.2f, %.2f) to (%.2f, %.2f)\n", x1, y1, x2, y2);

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
 * 示例 4: 完整的参数化建模流程
 *
 * 这个示例展示了如何使用 API 创建一个完整的参数化零件
 */
ProError CompleteParametricModeling() {
    ProError status;
    ProMdl model;
    double width = 100.0;
    double depth = 50.0;
    double height = 20.0;

    printf("=== Complete Parametric Modeling Example ===\n\n");

    // 1. 创建新零件
    status = CreateNewPart("example_box_api");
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

    // 4. 保存模型
    status = ProMdlSave(model);
    CHECK_ERROR(status, "Failed to save model");

    printf("\n=== Parametric modeling completed successfully ===\n");
    return PRO_TK_NO_ERROR;
}

/**
 * 主函数 - 用户初始化
 *
 * 在 Creo 中加载此 DLL 后，将自动执行此函数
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
