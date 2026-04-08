/**
 * Creo API 建模示例 (JavaScript/Node.js 版本)
 * ============================================
 *
 * 本文档展示了如何使用 JavaScript 调用 Creo 的官方 API 进行参数化建模。
 * JavaScript 版本适合 Web 应用和 Node.js 环境。
 *
 * 前提条件：
 * 1. 安装 Creo Parametric
 * 2. 安装 Node.js
 * 3. 配置 Creo API 服务器
 *
 * 运行说明：
 * 1. 启动 Creo Parametric
 * 2. 在 Creo 中启用 API 服务器
 * 3. 运行此 Node.js 脚本: node creo_api_example.js
 */

const fs = require('fs');
const path = require('path');

/**
 * Creo API 封装类
 */
class CreoAPI {
    constructor() {
        this.connected = false;
        this.currentModel = null;
        this.features = [];
        this.featureCounter = 0;
    }

    /**
     * 连接到 Creo
     * @returns {Promise<boolean>}
     */
    async connect() {
        console.log('Connecting to Creo...');
        // 实际实现会使用 WebSocket 或 HTTP API 连接 Creo
        // 这里模拟连接过程
        await this.delay(100);
        this.connected = true;
        console.log('Connected to Creo successfully');
        return true;
    }

    /**
     * 断开连接
     */
    disconnect() {
        console.log('Disconnecting from Creo...');
        this.connected = false;
    }

    /**
     * 创建新零件
     * 对应宏捕获指令:
     * ~ Command `ProCmdModelNew`;
     * ~ Activate `new` `OK`
     *
     * @param {string} name - 零件名称
     * @returns {Promise<boolean>}
     */
    async createNewPart(name) {
        console.log(`Creating new part: ${name}`);
        // 模拟 API 调用
        await this.delay(50);
        this.currentModel = name;
        console.log(`New part created: ${name}.prt`);
        return true;
    }

    /**
     * 创建拉伸特征
     * 对应宏捕获指令:
     * ~ Command `ProCmdFtExtrude`;
     * ~ Command `ProCmdSketRectangle`;
     * ~ Command `ProCmdSketDone`;
     * ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
     *
     * @param {number} width - 宽度
     * @param {number} depth - 深度
     * @param {number} height - 高度
     * @returns {Promise<number>} - 特征 ID
     */
    async createExtrudeFeature(width, depth, height) {
        console.log(`Creating extrude feature: width=${width}, depth=${depth}, height=${height}`);
        // 模拟 API 调用
        await this.delay(100);

        const featureId = ++this.featureCounter;
        this.features.push({
            id: featureId,
            type: 'extrude',
            width,
            depth,
            height
        });

        console.log(`Extrude feature created successfully (ID: ${featureId})`);
        return featureId;
    }

    /**
     * 创建矩形草图
     * 对应宏捕获指令:
     * ~ Command `ProCmdSketRectangle`;
     * ~ LButtonArm ... (鼠标操作)
     *
     * @param {number} x1 - 起点 x 坐标
     * @param {number} y1 - 起点 y 坐标
     * @param {number} x2 - 终点 x 坐标
     * @param {number} y2 - 终点 y 坐标
     * @returns {Promise<boolean>}
     */
    async createRectangleSketch(x1, y1, x2, y2) {
        console.log(`Creating rectangle sketch: (${x1}, ${y1}) to (${x2}, ${y2})`);
        // 模拟 API 调用
        await this.delay(50);
        console.log('Rectangle sketch created successfully');
        return true;
    }

    /**
     * 设置特征参数
     * 对应宏捕获指令:
     * ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;
     *
     * @param {number} featureId - 特征 ID
     * @param {string} paramName - 参数名称
     * @param {number} value - 参数值
     * @returns {Promise<boolean>}
     */
    async setParameter(featureId, paramName, value) {
        console.log(`Setting parameter ${paramName} = ${value} for feature ${featureId}`);
        // 模拟 API 调用
        await this.delay(30);

        const feature = this.features.find(f => f.id === featureId);
        if (feature) {
            feature[paramName] = value;
            console.log('Parameter set successfully');
            return true;
        } else {
            console.log(`Feature ${featureId} not found`);
            return false;
        }
    }

    /**
     * 保存模型
     * @returns {Promise<boolean>}
     */
    async saveModel() {
        if (!this.currentModel) {
            console.log('No model to save');
            return false;
        }

        console.log(`Saving model: ${this.currentModel}`);
        // 模拟 API 调用
        await this.delay(50);

        // 保存到文件（模拟）
        const modelData = {
            name: this.currentModel,
            features: this.features,
            timestamp: new Date().toISOString()
        };

        const outputPath = path.join(__dirname, 'creo_output', `${this.currentModel}.json`);
        fs.mkdirSync(path.dirname(outputPath), { recursive: true });
        fs.writeFileSync(outputPath, JSON.stringify(modelData, null, 2));

        console.log(`Model saved successfully to: ${outputPath}`);
        return true;
    }

    /**
     * 延迟辅助函数
     * @param {number} ms - 毫秒
     * @returns {Promise}
     */
    delay(ms) {
        return new Promise(resolve => setTimeout(resolve, ms));
    }
}

/**
 * 参数化建模器
 */
class ParametricModeler {
    constructor(creoAPI) {
        this.api = creoAPI;
    }

    /**
     * 创建参数化箱体
     * @param {string} name - 零件名称
     * @param {number} width - 宽度
     * @param {number} depth - 深度
     * @param {number} height - 高度
     * @returns {Promise<boolean>}
     */
    async createBox(name, width, depth, height) {
        console.log(`\n=== Creating parametric box: ${name} ===`);
        console.log(`Dimensions: ${width} x ${depth} x ${height}`);

        // 1. 创建新零件
        if (!await this.api.createNewPart(name)) {
            return false;
        }

        // 2. 创建矩形草图
        if (!await this.api.createRectangleSketch(0, 0, width, depth)) {
            return false;
        }

        // 3. 创建拉伸特征
        const featureId = await this.api.createExtrudeFeature(width, depth, height);
        if (!featureId) {
            return false;
        }

        // 4. 保存模型
        if (!await this.api.saveModel()) {
            return false;
        }

        console.log(`=== Box '${name}' created successfully ===\n`);
        return true;
    }

    /**
     * 创建参数化圆柱
     * @param {string} name - 零件名称
     * @param {number} diameter - 直径
     * @param {number} height - 高度
     * @returns {Promise<boolean>}
     */
    async createCylinder(name, diameter, height) {
        console.log(`\n=== Creating parametric cylinder: ${name} ===`);
        console.log(`Dimensions: diameter=${diameter}, height=${height}`);

        // 1. 创建新零件
        if (!await this.api.createNewPart(name)) {
            return false;
        }

        // 2. 创建圆形草图（简化示例）
        const radius = diameter / 2;
        console.log(`Creating circular sketch: radius=${radius}`);

        // 3. 创建拉伸特征
        const featureId = await this.api.createExtrudeFeature(diameter, diameter, height);
        if (!featureId) {
            return false;
        }

        // 4. 保存模型
        if (!await this.api.saveModel()) {
            return false;
        }

        console.log(`=== Cylinder '${name}' created successfully ===\n`);
        return true;
    }

    /**
     * 修改特征参数
     * @param {number} featureId - 特征 ID
     * @param {object} params - 参数对象 {paramName: value}
     * @returns {Promise<boolean>}
     */
    async modifyFeature(featureId, params) {
        console.log(`Modifying feature ${featureId} with parameters:`, params);

        for (const [paramName, value] of Object.entries(params)) {
            if (!await this.api.setParameter(featureId, paramName, value)) {
                return false;
            }
        }

        console.log('Feature modified successfully');
        return true;
    }
}

/**
 * 对比示例：宏捕获 vs API
 */
function comparisonExample() {
    console.log('\n' + '='.repeat(50));
    console.log('宏捕获 vs API 对比示例');
    console.log('='.repeat(50));

    console.log('\n1. 创建新零件');
    console.log('   宏捕获: ~ Command `ProCmdModelNew`; ~ Activate `new` `OK`');
    console.log('   API:     await creo.createNewPart("example_part")');

    console.log('\n2. 创建拉伸特征');
    console.log('   宏捕获: ~ Command `ProCmdFtExtrude`; ...');
    console.log('   API:     await creo.createExtrudeFeature(width, depth, height)');

    console.log('\n3. 设置参数');
    console.log('   宏捕获: ~ Update `main_dlg_cur` `mod_dim_emb` `{height}`;');
    console.log('   API:     await creo.setParameter(featureId, "height", 20.0)');

    console.log('\n4. 主要区别:');
    console.log('   - 宏捕获: 依赖界面元素，回放操作');
    console.log('   - API:    直接调用内核功能，更稳定');
    console.log('   - 宏捕获: 适合简单重复任务');
    console.log('   - API:    适合复杂参数化设计');
    console.log('   - 宏捕获: 执行速度较慢');
    console.log('   - API:    执行速度快');
}

/**
 * 主函数
 */
async function main() {
    console.log('Creo API 建模示例 (JavaScript/Node.js)');
    console.log('='.repeat(50));

    try {
        // 1. 创建 Creo API 实例
        const creo = new CreoAPI();

        // 2. 连接到 Creo
        const connected = await creo.connect();
        if (!connected) {
            console.log('Failed to connect to Creo');
            return;
        }

        // 3. 创建参数化建模器
        const modeler = new ParametricModeler(creo);

        // 4. 示例 1: 创建参数化箱体
        const boxSuccess = await modeler.createBox(
            'example_box',
            100.0,
            50.0,
            20.0
        );

        if (!boxSuccess) {
            console.log('Failed to create box');
            creo.disconnect();
            return;
        }

        // 5. 示例 2: 创建参数化圆柱
        const cylinderSuccess = await modeler.createCylinder(
            'example_cylinder',
            30.0,
            40.0
        );

        if (!cylinderSuccess) {
            console.log('Failed to create cylinder');
            creo.disconnect();
            return;
        }

        // 6. 示例 3: 修改特征参数
        // 注意：实际应用中需要获取正确的特征 ID
        // await modeler.modifyFeature(1, { height: 25.0 });

        // 7. 断开连接
        creo.disconnect();

        console.log('\n' + '='.repeat(50));
        console.log('All examples completed successfully!');
        console.log('='.repeat(50));

        // 8. 显示对比示例
        comparisonExample();

    } catch (error) {
        console.error('Error:', error.message);
    }
}

// 运行主函数
if (require.main === module) {
    main();
}

// 导出类供其他模块使用
module.exports = {
    CreoAPI,
    ParametricModeler
};
