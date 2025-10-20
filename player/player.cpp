//
// Created by shu18 on 25-10-19.
//

#include "player.h"
#include <QBrush>
#include <QPen>
#include <QDebug>
#include <QGraphicsScene>
#include "platform.h"

player::player(qreal x, qreal y, player_color color, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, 50, 50, parent), current_color(color) {
    setPos(x, y);
    // === 记录初始位置 ===
    initial_x_ = x;
    initial_y_ = y;
    init_player(color);
}

void player::init_player(player_color color_type) {
    QColor color = get_color_by_type(color_type);
    setBrush(QBrush(color));

    // 设置边框
    setPen(QPen(Qt::white, 2));
}

QColor player::get_color_by_type(player_color color_type) {
    switch (color_type) {
        case player_color::blue:
            return QColor(65, 105, 225); // 皇家蓝
        case player_color::red:
            return QColor(220, 20, 60); // 深红
        case player_color::green:
            return QColor(34, 139, 34); // 森林绿
        case player_color::yellow:
            return QColor(255, 215, 0); // 金色
        case player_color::purple:
            return QColor(147, 112, 219); // 中紫色
        case player_color::orange:
            return QColor(255, 140, 0); // 深橙色
        default:
            return Qt::white;
    }
}

const qreal player_accel = 200.0;

void player::move_left() {
    acceleration_x = -player_accel; // 向左加速
}

void player::move_right() {
    acceleration_x = player_accel; // 向右加速
}

void player::move_up() // 现在用于跳跃指令
{
    is_jump_key_held = true;

    // 只有在地面上时才能跳跃
}

QRectF player::get_next_entity_rect(qreal new_x, qreal new_y) const {
    // 返回角色在场景坐标系中下一帧的位置和大小
    return QRectF(new_x, new_y, rect().width(), rect().height());
}


void player::update_physics(qreal delta_time) {
    // 1. 应用重力
    if (!is_on_ground) {
        acceleration_y = gravity;
    } else {
        acceleration_y = 0.0;
        // 关键：在地面上时，垂直速度必须为0，防止累积。
        velocity_y = 0.0;
    }

    // 2. 更新速度： V = V_old + A * dt
    velocity_x += acceleration_x * delta_time;
    velocity_y += acceleration_y * delta_time;

    // 2.5 更新朝向（根据水平速度）
    if (velocity_x > 0.1) {
        facing_right_ = true;
    } else if (velocity_x < -0.1) {
        facing_right_ = false;
    }

    // 2.6 更新攻击状态
    update_attack();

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

    // 只有当：1) 键在本帧被按下  AND 2) 键在上一帧未被按下 (即按键的DOWN边沿)
    if (is_jump_key_held && !jump_key_was_held_last_frame) {
        if (jumps_available > 0) {
            // 执行跳跃逻辑
            // qDebug() << "JUMP EXECUTED (Edge). Jumps remaining:" << jumps_available;

            velocity_y = 0.0; // 重置垂直速度，确保二段跳不会在下落速度上叠加
            velocity_y = jump_velocity;

            // 消耗跳跃次数
            jumps_available--;

            // 调试输出 (如果需要)
            // qDebug() << "JUMP EXECUTED (Edge). Jumps remaining:" << jumps_available;
        }
    }
    // ----------------------------------------------------

    // 4. 更新位置： P = P_old + V * dt
    qreal new_x = x() + velocity_x * delta_time;
    qreal new_y = y() + velocity_y * delta_time;
    // -----------------------------------------------------------------
    // *** 5. 碰撞检测和修正 ***
    // -----------------------------------------------------------------
    is_on_ground = false; // 再次重置，等待本帧的碰撞确定
    bool landed_this_frame = false; // 跟踪本帧是否落地
    // *** A. 垂直碰撞检测 (落地) ***
    // (此处应先尝试移动到 new_y，然后检测碰撞并修正)

    // 优化：创建一个只检查垂直移动的矩形 (忽略复杂代码，沿用您的逻辑，但修正状态设置)
    QRectF vertical_test_rect = get_next_entity_rect(x(), new_y);

    // 查询场景对象 (使用 vertical_test_rect)
    QList<QGraphicsItem *> items_at_new_y = scene() ? scene()->items(vertical_test_rect) : QList<QGraphicsItem *>();

    for (QGraphicsItem *item: items_at_new_y) {
        Platform *platform = dynamic_cast<Platform *>(item);

        if (!platform) continue;
        // 1. 落地检测 (适用于 Ground 和 OneWayPlatform)
        if (velocity_y > 0) {
            // 玩家正在下落

            if (platform->getType() == Platform::TerrainType::Ground ||
                platform->getType() == Platform::TerrainType::OneWayPlatform) {
                // 确保角色当前位置的底部在平台顶部或上方
                if (y() + rect().height() <= platform->y()) {
                    new_y = platform->y() - rect().height(); // 修正位置

                    velocity_y = 0.0;
                    acceleration_y = 0.0;
                    is_on_ground = true;
                    landed_this_frame = true;
                    // 如果碰到地面或平台，停止垂直检测
                    break;
                }
            }
        }
    }
    // *** B. 水平碰撞检测 (撞墙) ***

    // 使用 new_y 修正后的位置来测试水平移动
    QRectF horizontal_test_rect = get_next_entity_rect(new_x, new_y);
    QList<QGraphicsItem *> items_at_new_x = scene() ? scene()->items(horizontal_test_rect) : QList<QGraphicsItem *>();

    for (QGraphicsItem *item: items_at_new_x) {
        Platform *platform = dynamic_cast<Platform *>(item);

        if (!platform) continue;

        if (platform->getType() == Platform::TerrainType::Wall) {
            // 实体地形都阻挡水平移动

            new_x = x(); // 修正X位置
            velocity_x = 0.0;
            break;
        }
    }
    // ----------------------------------------------------
    // *** 最后的地面状态和跳跃重置 (使用 landed_this_frame) ***
    // ----------------------------------------------------
    if (landed_this_frame) {
        jumps_available = max_jumps;
    }


    // 6. 应用新位置 (注意：setPos 只调用一次)
    setPos(new_x, new_y);

    // 7. 重置当前帧的加速度和按键状态 (保持不变)
    jump_key_was_held_last_frame = is_jump_key_held;
    is_jump_key_held = false;
    acceleration_x = 0.0;
}

// 在 player.cpp 中添加这些新函数

void player::attack() {
    // 检查冷却时间
    if (attack_cooldown_timer_ <= 0.0 && !is_attacking_) {
        is_attacking_ = true;
        attack_timer_ = attack_duration_;
        attack_cooldown_timer_ = attack_cooldown_;

        // 调试输出
        qDebug() << "玩家发动攻击!";
    }
}

void player::take_damage(int damage) {
    if (is_dead()) return;

    health_ -= damage;
    if (health_ < 0) health_ = 0;

    qDebug() << "玩家受到" << damage << "点伤害，剩余生命值:" << health_;

    // 可以添加击退效果
    if (!is_dead()) {
        // 简单的击退效果
        velocity_x = facing_right_ ? -100.0 : 100.0;
        velocity_y = -50.0;
    }
}

QRectF player::get_attack_hitbox() const {
    if (!is_attacking_) return QRectF();

    qreal attack_width = 60.0;
    qreal attack_height = 30.0;
    qreal attack_x, attack_y;

    // 根据朝向确定攻击框位置
    if (facing_right_) {
        attack_x = x() + rect().width();
    } else {
        attack_x = x() - attack_width;
    }

    attack_y = y() + rect().height() / 2 - attack_height / 2;

    return QRectF(attack_x, attack_y, attack_width, attack_height);
}

void player::update_attack() {
    // 更新攻击计时器
    if (is_attacking_) {
        attack_timer_ -= 0.016; // 假设每帧16ms
        if (attack_timer_ <= 0.0) {
            is_attacking_ = false;
        }
    }

    // 更新冷却计时器
    if (attack_cooldown_timer_ > 0.0) {
        attack_cooldown_timer_ -= 0.016;
    }
}

// 在 update_physics 函数开始处添加朝向更新
// === 复活方法 ===
void player::respawn() {
    health_ = max_health_;

    // 重置位置到初始位置
    setPos(initial_x_, initial_y_);

    // 重置物理状态
    velocity_x = 0.0;
    velocity_y = 0.0;
    acceleration_x = 0.0;
    acceleration_y = 0.0;
    is_on_ground = false;
    jumps_available = max_jumps;

    // 重置攻击状态
    is_attacking_ = false;
    attack_timer_ = 0.0;
    attack_cooldown_timer_ = 0.0;

    qDebug() << "玩家复活！生命值恢复至:" << health_;
}
