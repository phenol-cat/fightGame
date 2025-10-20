//
// Created by shu18 on 25-10-19.
//

#include "player.h"
#include <QBrush>
#include <QPen>
#include <QDebug>
#include <QGraphicsScene>
player::player(qreal x, qreal y, player_color color, QGraphicsItem* parent)
    : QGraphicsRectItem(0, 0, 50, 50, parent), current_color(color)
{
    setPos(x, y);
    init_player(color);
}

void player::init_player(player_color color_type)
{
    QColor color = get_color_by_type(color_type);
    setBrush(QBrush(color));

    // 设置边框
    setPen(QPen(Qt::white, 2));
}

QColor player::get_color_by_type(player_color color_type)
{
    switch(color_type) {
        case player_color::blue:
            return QColor(65, 105, 225);    // 皇家蓝
        case player_color::red:
            return QColor(220, 20, 60);     // 深红
        case player_color::green:
            return QColor(34, 139, 34);     // 森林绿
        case player_color::yellow:
            return QColor(255, 215, 0);     // 金色
        case player_color::purple:
            return QColor(147, 112, 219);   // 中紫色
        case player_color::orange:
            return QColor(255, 140, 0);     // 深橙色
        default:
            return Qt::white;
    }
}

const qreal player_accel = 200.0;

void player::move_left()
{
    acceleration_x = -player_accel; // 向左加速
}

void player::move_right()
{
    acceleration_x = player_accel; // 向右加速
}

void player::move_up() // 现在用于跳跃指令
{
    is_jump_key_held = true;
    // 只有在地面上时才能跳跃
}

void player::update_physics(qreal delta_time)
{
    // 1. 应用重力
    if (y() < ground_y) {
        acceleration_y = gravity; // 持续施加重力
    } else {
        acceleration_y = 0.0;
    }

    // 2. 更新速度： V = V_old + A * dt
    velocity_x += acceleration_x * delta_time;
    velocity_y += acceleration_y * delta_time;

    // 3. 施加摩擦和限速 (只对水平速度)
    if (acceleration_x == 0.0) {

        qreal friction_amount = friction_force * delta_time; // 计算本帧的摩擦力减速量

        if (velocity_x > 0) {
            // 向右移动，摩擦力向左 (减速)
            velocity_x -= friction_amount;
            // 确保速度不会过零
            if (velocity_x < 0) {
                velocity_x = 0;
            }
        } else if (velocity_x < 0) {
            // 向左移动，摩擦力向右 (加速到零)
            velocity_x += friction_amount;
            // 确保速度不会过零
            if (velocity_x > 0) {
                velocity_x = 0;
            }
        }
    }

    // 限制最大速度
    if (velocity_x > max_speed) velocity_x = max_speed;
    if (velocity_x < -max_speed) velocity_x = -max_speed;

    // ----------------------------------------------------
    // *** 关键新增：跳跃边沿检测和执行 ***
    // ----------------------------------------------------
    // 只有当：1) 键在本帧被按下  AND 2) 键在上一帧未被按下 (即按键的DOWN边沿)
    if (is_jump_key_held && !jump_key_was_held_last_frame) {

        if (jumps_available > 0) {
            // 执行跳跃逻辑
            qDebug() << "JUMP EXECUTED (Edge). Jumps remaining:" << jumps_available;

            velocity_y = 0.0; // 重置垂直速度，确保二段跳不会在下落速度上叠加
            velocity_y = jump_velocity;

            // 消耗跳跃次数
            jumps_available--;

            // 调试输出 (如果需要)
             qDebug() << "JUMP EXECUTED (Edge). Jumps remaining:" << jumps_available;
        }
    }
    // ----------------------------------------------------

    // 4. 更新位置： P = P_old + V * dt
    qreal new_x = x() + velocity_x * delta_time;
    qreal new_y = y() + velocity_y * delta_time;

    // 5. 边界和地面检测 (Platformer Logic)

    // 边界检测 (例如，限制在场景宽度内)
    if (new_x < 0) new_x = 0;
    if (new_x > scene()->width() - rect().width()) new_x = scene()->width() - rect().width();

    // 地面检测 (如果将要低于地面，则修正到地面，并重置垂直状态和跳跃次数)
    if (new_y >= ground_y) {
        new_y = ground_y;

        // 停止垂直运动和清除重力积累
        velocity_y = 0.0;
        acceleration_y = 0.0;

        // 恢复二段跳次数
        jumps_available = max_jumps;
    }

    // 6. 应用新位置
    setPos(new_x, new_y);

    // ----------------------------------------------------
    // 7. 重置当前帧的加速度和按键状态 (重要维护步骤)
    // ----------------------------------------------------

    // 记录当前帧的按键状态，供下一帧的边沿检测使用
    jump_key_was_held_last_frame = is_jump_key_held;

    // 清除本帧的按键信号，等待下一帧的 process_player_movement 重新设置
    is_jump_key_held = false;

    // 重置操作加速度
    acceleration_x = 0.0;
}
