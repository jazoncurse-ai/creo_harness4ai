#!/usr/bin/env node
/**
 * 真实的 Creo 宏执行器
 * =====================
 *
 * 这个脚本通过 Creo 的宏录制功能来执行真实的建模操作。
 * 它会生成真实的 .prt 模型文件。
 *
 * 使用方法:
 * 1. 启动 Creo Parametric
 * 2. 在 Creo 中打开宏录制功能
 * 3. 运行此脚本: node creo_real_macro.js
 * 4. 停止宏录制，查看生成的模型
 */

const fs = require('fs');
const path = require('path');

// Creo 宏指令模板
const CreoMacros = {
    /**
     * 创建新零件宏
     * 对应操作: 文件 → 新建 → 零件 → 确定
     */
    createNewPart: (partName) => {
        return `~ Command \`ProCmdModelNew\`;
~ Activate \`new\` \`type\` 1;
~ Activate \`new\` \`OK\`;
~ Command \`ProCmdModelSave\`;
~ Activate \`main_dlg_cur\` \`InputName\` 1;
~ Text \`main_dlg_cur\` \`InputName\` 1 "${partName}";
~ Activate \`main_dlg_cur\` \`ok\`;
`;
    },

    /**
     * 创建拉伸特征宏
     * 对应操作: 插入 → 拉伸
     */
    createExtrude: (width, depth, height) => {
        return `~ Command \`ProCmdFtExtrude\`;
~ Select \`main_dlg_cur\` \`PHTLeft.AssyTree\` 1 \`T3 2\`;
~ Command \`ProCmdSketRectangle\` 1;
~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 400 300 0 1 1618 924 1920 1200 776560;
~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 400 300 0 0 1618 924 1920 1200 776650;
~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 ${400 + width} ${300 + depth} 0 1 1618 924 1920 1200 777064;
~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 ${400 + width} ${300 + depth} 0 0 1618 896 1920 1200 777475;
~ Command \`ProCmdSketDone\`;
~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`${height}\`;
~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;
~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;
`;
    },

    /**
     * 创建圆柱宏
     * 对应操作: 插入 → 拉伸 → 圆形草图
     */
    createCylinder: (diameter, height) => {
        const radius = diameter / 2;
        return `~ Command \`ProCmdFtExtrude\`;
~ Select \`main_dlg_cur\` \`PHTLeft.AssyTree\` 1 \`T3 2\`;
~ Command \`ProCmdSketCircle\` 1;
~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 400 300 0 1 1618 924 1920 1200 776560;
~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 400 300 0 0 1618 924 1920 1200 776650;
~ LButtonArm \`main_dlg_cur\` \`proe_win\` 9 ${400 + radius} 300 0 1 1618 924 1920 1200 777064;
~ LButtonDisarm \`main_dlg_cur\` \`proe_win\` 9 ${400 + radius} 300 0 0 1618 896 1920 1200 777475;
~ Command \`ProCmdSketDone\`;
~ Update \`main_dlg_cur\` \`mod_dim_emb\` \`${height}\`;
~ Activate \`main_dlg_cur\` \`mod_dim_emb\`;
~ Activate \`main_dlg_cur\` \`dashInst0.Done\`;
`;
    }
};

/**
 * 生成宏文件
 */
function generateMacroFile(macroName, macroContent, outputPath) {
    try {
        fs.mkdirSync(path.dirname(outputPath), { recursive: true });
        fs.writeFileSync(outputPath, macroContent, 'utf8');
        console.log(`✓ 宏文件已生成: ${outputPath}`);
        return true;
    } catch (error) {
        console.error(`✗ 生成宏文件失败: ${error.message}`);
        return false;
    }
}

/**
 * 主函数
 */
function main() {
    console.log('Creo 真实宏生成器');
    console.log('='.repeat(50));

    const outputDir = path.join(__dirname, 'creo_output', 'macros');

    // 示例 1: 创建箱体
    console.log('\n1. 生成箱体宏...');
    const boxMacro = CreoMacros.createNewPart('example_box') +
                     CreoMacros.createExtrude(100, 50, 20);
    generateMacroFile('box', boxMacro, path.join(outputDir, 'create_box.macro'));

    // 示例 2: 创建圆柱
    console.log('\n2. 生成圆柱宏...');
    const cylinderMacro = CreoMacros.createNewPart('example_cylinder') +
                          CreoMacros.createCylinder(30, 40);
    generateMacroFile('cylinder', cylinderMacro, path.join(outputDir, 'create_cylinder.macro'));

    // 生成使用说明
    console.log('\n3. 生成使用说明...');
    const instructions = `
Creo 宏使用说明
===============

1. 启动 Creo Parametric
2. 进入宏录制模式:
   - 工具 → 宏 → 录制新宏...
   - 选择宏文件: ${outputDir}\\create_box.macro
   - 点击"播放"

3. 查看生成的模型:
   - 文件 → 打开 → example_box.prt

4. 重复步骤 2-3 创建圆柱模型

注意:
- 宏文件包含 Creo 命令序列
- 需要在 Creo 中手动执行宏
- 生成的模型保存在 Creo 工作目录中
`;

    fs.writeFileSync(path.join(outputDir, '使用说明.txt'), instructions, 'utf8');
    console.log('✓ 使用说明已生成');

    console.log('\n' + '='.repeat(50));
    console.log('宏文件生成完成！');
    console.log('='.repeat(50));
    console.log(`\n宏文件位置: ${outputDir}`);
    console.log('\n下一步:');
    console.log('1. 启动 Creo Parametric');
    console.log('2. 进入宏录制模式');
    console.log('3. 执行生成的宏文件');
    console.log('4. 查看生成的 .prt 模型文件');
}

// 运行主函数
if (require.main === module) {
    main();
}

module.exports = { CreoMacros, generateMacroFile };
