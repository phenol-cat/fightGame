//
// Created by shu18 on 25-10-19.
//
#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QColor>

class player : public QGraphicsRectItem
{
public:
    // 预定义颜色选项
    enum class player_color {
        blue = 0,
        red = 1,
        green = 2,
        yellow = 3,
        purple = 4,
        orange = 5
    };

    player(qreal x, qreal y, player_color color, QGraphicsItem* parent = nullptr);
    QRectF get_next_entity_rect(qreal new_x, qreal new_y) const;
    // 新增：应用水平加速度
    void accelerate_x(qreal acc);

    // 新增：应用垂直加速度（用于跳跃和重力）
    void accelerate_y(qreal acc);

    // 新增：物理更新函数，在游戏循环中调用
    void update_physics(qreal delta_time); // delta_time 是每帧经过的时间

    // 通用移动函数
    void move_left();
    void move_right();
    void move_up();
    void move_down();

    // 获取颜色
    static QColor get_color_by_type(player_color color_type);

protected:
    bool is_on_ground = false;
    player_color current_color;
    int jumps_available = 2;
    const int max_jumps = 2;
    // --- 追踪输入状态 ---
    // 标记跳跃键在本帧是否被按下 (由 move_up() 设置)
    bool is_jump_key_held = false;
    // 标记跳跃键在上一帧是否被按下 (由 update_physics() 更新)
    bool jump_key_was_held_last_frame = false;

    // --- 新增的物理属性 ---
    qreal velocity_x = 0.0;     // X轴速度
    qreal velocity_y = 0.0;     // Y轴速度
    qreal acceleration_x = 0.0; // X轴加速度
    qreal acceleration_y = 0.0; // Y轴加速度

    // 定义物理常量 (可以在构造函数或常量文件中初始化)
    const qreal max_speed = 80.0;   // 最大水平速度
    const qreal friction_force = 20.5;
    const qreal jump_velocity = -400.0; // 初始跳跃速度 (Y轴向上为负)
    const qreal gravity = 400.0;       // 重力加速度 (Y轴向下为正)
    const qreal ground_y = 550.0;

private:
    void init_player(player_color color_type);
};

#endif // PLAYER_H