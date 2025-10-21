#ifndef GAME_CONSTANTS_H
#define GAME_CONSTANTS_H

// 游戏常量定义命名空间
namespace GameConstants {
    // 窗口尺寸相关常量
    constexpr qreal WINDOW_WIDTH = 960;
    constexpr qreal WINDOW_HEIGHT = 600;

    // 场景尺寸相关常量
    constexpr qreal SCENE_WIDTH = 1200.0;        // 场景宽度
    constexpr qreal SCENE_HEIGHT = 700.0;        // 场景高度
    constexpr qreal WALL_THICKNESS = 15.0;       // 墙壁厚度

    // 游戏循环相关常量
    constexpr qreal FRAME_RATE_MS = 16.0;        // 帧率（毫秒），约60FPS
    constexpr qreal RESPAWN_DELAY = 2.0;         // 复活延迟时间（秒）

    // 玩家初始位置常量
    constexpr qreal PLAYER1_START_X = 200.0;     // 玩家1初始X坐标
    constexpr qreal PLAYER1_START_Y = 100.0;     // 玩家1初始Y坐标
    constexpr qreal PLAYER2_START_X = 1000.0;    // 玩家2初始X坐标
    constexpr qreal PLAYER2_START_Y = 100.0;     // 玩家2初始Y坐标

    // 平台参数常量
    constexpr qreal FLOATING_PLATFORM_WIDTH = 300.0;  // 浮动平台宽度
    constexpr qreal FLOATING_PLATFORM_Y = 400.0;      // 浮动平台Y坐标
    constexpr qreal GROUND_Y_TOP = 600.0;             // 地面顶部Y坐标
    constexpr qreal GROUND_HEIGHT = 100.0;            // 地面高度

    // 相机参数常量
    constexpr qreal CAMERA_MARGIN = 100.0;       // 相机边距
    constexpr qreal MAX_CAMERA_SCALE = 1.0;      // 最大相机缩放比例
    constexpr qreal MIN_CAMERA_SCALE = 0.79;      // 最小相机缩放比例

    // UI界面参数常量
    constexpr int HEALTH_BAR_HEIGHT = 60;        // 血条高度
    constexpr int HEALTH_BAR_WIDTH = 200;        // 血条宽度
    constexpr int HEALTH_BAR_MARGIN = 20;        // 血条边距
}

#endif