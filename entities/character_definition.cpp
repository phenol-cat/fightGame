//
// Created by shenlehan233 on 25-10-24.
//

#include "character_definition.h"
#include "../common/game_config.h"

Character::Character(int id, const QString& name, const QColor& color, const Stats& stats)
    : id_(id), name_(name), color_(color), stats_(stats) {
}

// 默认角色
Character Character::getDefaultCharacter() {
    Stats defaultStats = {
        80.0,    //角色宽度
        80.0,    //角色高度
        400.0,   // 最大速度
        3200.0,  // 加速度
        -800.0,  // 跳跃速度
        1000,    // 最大生命值
        200,     // 攻击伤害
        30.0,    // 攻击宽度
        15.0,    // 攻击高度
        0.1,     // 攻击持续时间
        0.5,     // 攻击冷却时间

        // 藏狐嘤嘤的防御属性
        0.4,     // 防御伤害减免因子
        0.4,     // 防御移动速度因子

        // 藏狐嘤嘤的冲刺属性
        0.1,    // 冲刺持续时间
        0.5,     // 冲刺冷却时间
        200.0,   // 冲刺距离

        // 藏狐嘤嘤的精力属性
        100,     // 最大精力值
        15,      // 攻击精力消耗
        20,      // 冲刺精力消耗
        0.25,     // 防御精力消耗因子
        25.0     // 精力恢复速度
    };

    return Character(0, "藏狐嘤嘤", QColor(65, 105, 225), defaultStats);
}

// 根据ID获取角色
Character Character::getCharacterById(int id) {
    switch (id) {
        case 0:
            return getDefaultCharacter();

        case 1: {
            Stats stats = {
                80.0,    // 角色宽度
                80.0,    // 角色高度
                400.0,   // 最大速度
                3200.0,  // 加速度
                -800.0,  // 跳跃速度
                1000,    // 最大生命值
                200,     // 攻击伤害
                30.0,    // 攻击宽度
                15.0,    // 攻击高度
                0.1,     // 攻击持续时间
                0.5,     // 攻击冷却时间

                // 刺客的防御属性
                0.4,     // 防御伤害减免因子
                0.4,     // 防御移动速度因子

                // 刺客的冲刺属性
                0.1,     // 冲刺持续时间
                0.5,     // 冲刺冷却时间
                200.0,   // 冲刺距离

                // 刺客的精力属性
                100,     // 最大精力值
                15,      // 攻击精力消耗
                20,      // 冲刺精力消耗
                0.25,    // 防御精力消耗因子
                25.0     // 精力恢复速度
            };
            return Character(1, "刺客", QColor(220, 20, 60), stats);
        }

        case 2: {
            Stats stats = {
                80.0,    // 角色宽度
                80.0,    // 角色高度
                200.0,   // 最大速度
                2000.0,  // 加速度
                -600.0,  // 跳跃速度
                2000,    // 最大生命值
                100,     // 攻击伤害
                120.0,   // 攻击宽度
                30.0,    // 攻击高度
                0.5,     // 攻击持续时间
                2.0,     // 攻击冷却时间

                // 坦克的防御属性
                0.1,     // 防御伤害减免因子
                0.05,    // 防御移动速度因子

                // 坦克的冲刺属性
                0.15,    // 冲刺持续时间
                1.5,     // 冲刺冷却时间
                150.0,   // 冲刺距离

                // 坦克的精力属性
                100,     // 最大精力值
                30,      // 攻击精力消耗
                30,      // 冲刺精力消耗
                0.05,    // 防御精力消耗因子
                15.0     // 精力恢复速度
            };
            return Character(2, "坦克", QColor(34, 139, 34), stats);
        }

        default:
            return getDefaultCharacter();
    }
}