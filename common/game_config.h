//
// Created by 22232 on 2025/10/21.
//

#ifndef GAME_CONSTANTS_H
#define GAME_CONSTANTS_H

// 游戏常量定义命名空间
namespace GameConstants {
    // 场景尺寸相关常量
    constexpr qreal SCENE_WIDTH = 1520.0;       // 场景宽度
    constexpr qreal SCENE_HEIGHT = 855.0;       // 场景高度
    constexpr qreal WALL_THICKNESS = 5.0;       // 墙壁厚度

    // 窗口尺寸相关常量
    constexpr qreal WINDOW_WIDTH = SCENE_WIDTH * 0.8;      // 窗口宽度
    constexpr qreal WINDOW_HEIGHT = SCENE_HEIGHT * 0.8;    // 窗口高度

    // 界面场景尺寸
    constexpr qreal UI_SCENE_WIDTH = WINDOW_WIDTH;     // 界面场景宽度
    constexpr qreal UI_SCENE_HEIGHT = WINDOW_HEIGHT;   // 界面场景高度

    // 游戏循环相关常量
    constexpr qreal FRAME_RATE_MS = 16.0;        // 帧率（毫秒），约60FPS
    constexpr qreal RESPAWN_DELAY = 2.0;         // 复活延迟时间（秒）

    // 玩家初始位置常量
    constexpr qreal PLAYER1_START_X = SCENE_WIDTH * 0.2;                // 玩家1初始X坐标
    constexpr qreal PLAYER1_START_Y = SCENE_HEIGHT * 0.2;               // 玩家1初始Y坐标
    constexpr qreal PLAYER2_START_X = SCENE_WIDTH - PLAYER1_START_X;    // 玩家2初始X坐标
    constexpr qreal PLAYER2_START_Y = PLAYER1_START_Y;                  // 玩家2初始Y坐标

    // 平台参数常量
    constexpr qreal GROUND_HEIGHT = 5.0;                                                 // 地面高度
    constexpr qreal GROUND_Y_TOP = SCENE_HEIGHT - GROUND_HEIGHT;                         // 地面顶部Y坐标
    constexpr qreal FLOATING_PLATFORM_WIDTH = SCENE_WIDTH * 0.2;                         // 浮动平台宽度
    constexpr qreal FLOATING_PLATFORM_X = (SCENE_WIDTH - FLOATING_PLATFORM_WIDTH) / 2.0; // 浮动平台X坐标
    constexpr qreal FLOATING_PLATFORM_Y = GROUND_Y_TOP - 150.0;                          // 浮动平台Y坐标

    // 相机参数常量
    constexpr qreal CAMERA_MARGIN = 100.0;      // 相机边距
    constexpr qreal MAX_CAMERA_SCALE = 1.0;     // 最大相机缩放比例
    constexpr qreal MIN_CAMERA_SCALE = 0.8;     // 最小相机缩放比例

    // UI界面参数常量
    constexpr int HEALTH_BAR_HEIGHT = 22;                                       // 血条高度
    constexpr int ENERGY_BAR_HEIGHT = 12;                                       // 精力条高度
    constexpr int STATUS_WIDGET_HEIGHT = HEALTH_BAR_HEIGHT + ENERGY_BAR_HEIGHT; // 状态条高度
    constexpr int STATUS_WIDGET_WIDTH = WINDOW_WIDTH * 0.4;                     // 状态条宽度
    constexpr int STATUS_WIDGET_VERTICAL_MARGIN = 30;                           // 状态条垂直边距
    constexpr int STATUS_WIDGET_HORIZONTAL_MARGIN = 30;                         // 状态条水平边距

    // 界面布局常量
    constexpr qreal UI_TITLE_Y = 100.0;                        // 标题Y坐标
    constexpr qreal UI_SETTINGS_TITLE_Y = 100.0;               // 设置界面标题Y坐标
    constexpr qreal UI_BUTTON_START_Y = 350.0;                 // 按钮起始Y坐标
    constexpr qreal UI_BUTTON_SPACING = 30.0;                  // 按钮间距
    constexpr qreal UI_CHARACTER_LABEL_Y = 175.0;              // 角色选择标签Y坐标
    constexpr qreal UI_CHARACTER_BOXES_Y = 225.0;              // 角色选择框Y坐标
    constexpr qreal UI_CHARACTER_CONFIRM_Y = 350.0;            // 角色确认按钮Y坐标

    // 按钮尺寸常量
    constexpr qreal UI_BUTTON_WIDTH = 200.0;                   // 按钮宽度
    constexpr qreal UI_BUTTON_HEIGHT = 60.0;                   // 按钮高度

    // 角色选择界面常量
    constexpr qreal CHARACTER_BOX_SIZE = 80.0;                 // 角色选择框大小
    constexpr qreal CHARACTER_SPACING = 20.0;                  // 角色选择框间距

    // 所有角色共享的物理常量
    constexpr qreal SHARED_GRAVITY = 2000.0;                   // 重力
    constexpr qreal SHARED_FRICTION = 300.0;                   // 摩擦力
    constexpr qreal SHARED_DEFEND_AIR_ALLOWANCE = 0.1;         // 空中防御时间窗口

    // 角色相关常量
    constexpr int CHARACTER_COUNT = 3;                         // 角色数量
    constexpr int WIN = 1;                                     // 获胜所需击倒次数
}

#endif