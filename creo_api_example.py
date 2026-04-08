#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Creo API 建模示例 (Python 版本)
===============================

本文档展示了如何使用 Python 调用 Creo 的官方 API 进行参数化建模。
Python 版本更容易理解和使用，适合快速原型开发。

前提条件：
1. 安装 Creo Parametric
2. 安装 Python (推荐 3.7+)
3. 配置 Creo API 路径

运行说明：
1. 启动 Creo Parametric
2. 在 Creo 中启用 API 服务器
3. 运行此 Python 脚本
"""

import sys
import os
import time
from typing import List, Tuple, Optional

# 模拟 Creo API 类（实际使用时需要导入真实的 Pro/TOOLKIT 库）
class CreoAPI:
    """Creo API 封装类"""

    def __init__(self):
        self.connected = False
        self.current_model = None

    def connect(self) -> bool:
        """连接到 Creo"""
        print("Connecting to Creo...")
        # 实际实现会使用 socket 或 COM 接口连接 Creo
        self.connected = True
        print("Connected to Creo successfully")
        return True

    def disconnect(self):
        """断开连接"""
        print("Disconnecting from Creo...")
        self.connected = False

    def create_new_part(self, name: str) -> bool:
        """创建新零件

        对应宏捕获指令:
        ~ Command `ProCmdModelNew`;
        ~ Activate `new` `OK`
        """
        print(f"Creating new part: {name}")
        # 实际实现会调用 ProMdlNew()
        self.current_model = name
        print(f"New part created: {name}.prt")
        return True

    def create_extrude_feature(self, width: float, depth: float, height: float) -> bool:
        """创建拉伸特征

        对应宏捕获指令:
        ~ Command `ProCmdFtExtrude`;
        ~ Command `ProCmdSketRectangle`;
        ~ Command `ProCmdSketDone`;
        ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
        """
        print(f"Creating extrude feature: width={width}, depth={depth}, height={height}")
        # 实际实现会调用 ProFeatureCreate()
        print("Extrude feature created successfully")
        return True

    def create_rectangle_sketch(self, x1: float, y1: float, x2: float, y2: float) -> bool:
        """创建矩形草图

        对应宏捕获指令:
        ~ Command `ProCmdSketRectangle`;
        ~ LButtonArm ... (鼠标操作)
        """
        print(f"Creating rectangle sketch: ({x1}, {y1}) to ({x2}, {y2})")
        # 实际实现会调用 ProSketchCreate() 和 Pro2dPlineCreate()
        print("Rectangle sketch created successfully")
        return True

    def set_parameter(self, feature_id: int, param_name: str, value: float) -> bool:
        """设置特征参数

        对应宏捕获指令:
        ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
        """
        print(f"Setting parameter {param_name} = {value} for feature {feature_id}")
        # 实际实现会调用 ProParamvalueSet()
        print("Parameter set successfully")
        return True

    def save_model(self) -> bool:
        """保存模型"""
        if not self.current_model:
            print("No model to save")
            return False

        print(f"Saving model: {self.current_model}")
        # 实际实现会调用 ProMdlSave()
        print("Model saved successfully")
        return True


class ParametricModeler:
    """参数化建模器"""

    def __init__(self, creo_api: CreoAPI):
        self.api = creo_api
        self.features = []

    def create_box(self, name: str, width: float, depth: float, height: float) -> bool:
        """创建参数化箱体

        Args:
            name: 零件名称
            width: 宽度
            depth: 深度
            height: 高度

        Returns:
            是否成功
        """
        print(f"\n=== Creating parametric box: {name} ===")
        print(f"Dimensions: {width} x {depth} x {height}")

        # 1. 创建新零件
        if not self.api.create_new_part(name):
            return False

        # 2. 创建矩形草图
        if not self.api.create_rectangle_sketch(0, 0, width, depth):
            return False

        # 3. 创建拉伸特征
        if not self.api.create_extrude_feature(width, depth, height):
            return False

        # 4. 保存模型
        if not self.api.save_model():
            return False

        print(f"=== Box '{name}' created successfully ===\n")
        return True

    def create_cylinder(self, name: str, diameter: float, height: float) -> bool:
        """创建参数化圆柱

        Args:
            name: 零件名称
            diameter: 直径
            height: 高度

        Returns:
            是否成功
        """
        print(f"\n=== Creating parametric cylinder: {name} ===")
        print(f"Dimensions: diameter={diameter}, height={height}")

        # 1. 创建新零件
        if not self.api.create_new_part(name):
            return False

        # 2. 创建圆形草图（简化示例）
        radius = diameter / 2
        print(f"Creating circular sketch: radius={radius}")

        # 3. 创建拉伸特征
        if not self.api.create_extrude_feature(diameter, diameter, height):
            return False

        # 4. 保存模型
        if not self.api.save_model():
            return False

        print(f"=== Cylinder '{name}' created successfully ===\n")
        return True

    def modify_feature(self, feature_id: int, params: dict) -> bool:
        """修改特征参数

        Args:
            feature_id: 特征 ID
            params: 参数字典 {param_name: value}

        Returns:
            是否成功
        """
        print(f"Modifying feature {feature_id} with parameters: {params}")

        for param_name, value in params.items():
            if not self.api.set_parameter(feature_id, param_name, value):
                return False

        print("Feature modified successfully")
        return True


def main():
    """主函数：演示 Creo API 建模"""
    print("Creo API 建模示例 (Python)")
    print("=" * 50)

    # 1. 创建 Creo API 实例
    creo = CreoAPI()

    # 2. 连接到 Creo
    if not creo.connect():
        print("Failed to connect to Creo")
        return

    # 3. 创建参数化建模器
    modeler = ParametricModeler(creo)

    # 4. 示例 1: 创建参数化箱体
    success = modeler.create_box(
        name="example_box",
        width=100.0,
        depth=50.0,
        height=20.0
    )

    if not success:
        print("Failed to create box")
        creo.disconnect()
        return

    # 5. 示例 2: 创建参数化圆柱
    success = modeler.create_cylinder(
        name="example_cylinder",
        diameter=30.0,
        height=40.0
    )

    if not success:
        print("Failed to create cylinder")
        creo.disconnect()
        return

    # 6. 示例 3: 修改特征参数
    # 注意：实际应用中需要获取正确的特征 ID
    # modeler.modify_feature(feature_id=1, params={"height": 25.0})

    # 7. 断开连接
    creo.disconnect()

    print("\n" + "=" * 50)
    print("All examples completed successfully!")
    print("=" * 50)


def comparison_example():
    """对比示例：宏捕获 vs API"""
    print("\n" + "=" * 50)
    print("宏捕获 vs API 对比示例")
    print("=" * 50)

    print("\n1. 创建新零件")
    print("   宏捕获: ~ Command `ProCmdModelNew`; ~ Activate `new` `OK`")
    print("   API:     creo.create_new_part('example_part')")

    print("\n2. 创建拉伸特征")
    print("   宏捕获: ~ Command `ProCmdFtExtrude`; ...")
    print("   API:     creo.create_extrude_feature(width, depth, height)")

    print("\n3. 设置参数")
    print("   宏捕获: ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;")
    print("   API:     creo.set_parameter(feature_id, 'height', 20.0)")

    print("\n4. 主要区别:")
    print("   - 宏捕获: 依赖界面元素，回放操作")
    print("   - API:    直接调用内核功能，更稳定")
    print("   - 宏捕获: 适合简单重复任务")
    print("   - API:    适合复杂参数化设计")


if __name__ == "__main__":
    # 运行主示例
    main()

    # 显示对比示例
    comparison_example()
