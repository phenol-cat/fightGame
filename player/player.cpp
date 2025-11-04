//
// Created by shu18 on 25-10-19.
//

#include "player.h"
#include "platform.h"
#include <QBrush>
#include <QPen>
#include <QGraphicsScene>

player::player(qreal x, qreal y, int characterId, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, 50, 50, parent), character_(Character::getCharacterById(characterId)) {
    setPos(x, y);
    initial_x_ = x;
    initial_y_ = y;
    collision_rect_ = QRectF(0, 0, 50, 50);

    Character::Stats stats = character_.getStats();
    max_health_ = stats.maxHealth;
    health_ = max_health_;
    attack_damage_ = stats.attackDamage;
    
    init_player();
}

// 初始化玩家外观
void player::init_player() {
    QColor color = character_.getColor();
    setBrush(QBrush(color));
    setPen(QPen(Qt::white, 2));
}

// 设定不同颜色类型
QColor player::get_color_by_type(player_color color_type) {
    switch (color_type) {
        case player_color::blue:
            return QColor(65, 105, 225);
        case player_color::red:
            return QColor(220, 20, 60);
        case player_color::green:
            return QColor(34, 139, 34);
        case player_color::yellow:
            return QColor(255, 215, 0);
        case player_color::purple:
            return QColor(147, 112, 219);
        case player_color::orange:
            return QColor(255, 140, 0);
        default:
            return Qt::white;
    }
}

// 应用水平加速度
void player::accelerate_x(qreal acc) {
    acceleration_x += acc;
}

// 应用垂直加速度，用于跳跃和重力
void player::accelerate_y(qreal acc) {
    acceleration_y += acc;
}

// 向左移动
void player::move_left() {
    Character::Stats stats = character_.getStats();
    acceleration_x = -stats.acceleration;
}

// 向右移动
void player::move_right() {
    Character::Stats stats = character_.getStats();
    acceleration_x = stats.acceleration;
}

// 向上跳跃
void player::move_up() {
    is_jump_key_held = true;
}

// 从单向平台下落
void player::move_down() {
    if (is_on_ground) {
        trigger_drop_ = true;
        is_on_ground = false; // 强制脱离地面，下一帧开始应用重力
    }
}

// 设置碰撞框
void player::set_collision_rect(const QRectF& rect) {
    collision_rect_ = rect;
}

// 获取碰撞框
QRectF player::get_collision_rect() const {
    return collision_rect_;
}

// 获取玩家下一帧的位置矩形
QRectF player::get_next_entity_rect(qreal new_x, qreal new_y) const {
    QRectF collision_rect = get_collision_rect();
    return QRectF(new_x + collision_rect.x(), new_y + collision_rect.y(),
                  collision_rect.width(), collision_rect.height());
}

// 检查垂直方向碰撞
bool player::check_vertical_collision(qreal new_y, qreal& corrected_y) const {
    if (!scene()) return false;

    QRectF vertical_test_rect = get_next_entity_rect(x(), new_y);
    QList<QGraphicsItem *> items_at_new_y = scene()->items(vertical_test_rect);

    QRectF collision_rect = get_collision_rect();
    Character::Stats stats = character_.getStats();

    for (QGraphicsItem *item: items_at_new_y) {
        Platform *platform = dynamic_cast<Platform *>(item);
        if (!platform) continue;

        // 碰撞检测
        QRectF platform_rect = platform->mapToScene(platform->boundingRect()).boundingRect();

        if (velocity_y > 0) { // 下落状态
            if (platform->getType() == Platform::TerrainType::Ground ||
                platform->getType() == Platform::TerrainType::OneWayPlatform) {

                // 忽略单向平台的碰撞以实现下落
                if (platform->getType() == Platform::TerrainType::OneWayPlatform && trigger_drop_) {
                    continue;
                }

                // 检查玩家底部是否接触到平台顶部
                qreal player_bottom = new_y + collision_rect.y() + collision_rect.height();
                qreal platform_top = platform_rect.y();

                // 对于单向平台，只有当玩家从上方落下时才碰撞
                if (platform->getType() == Platform::TerrainType::OneWayPlatform) {
                    qreal player_top = new_y + collision_rect.y();  // 玩家顶部位置
                    qreal previous_player_bottom = y() + collision_rect.y() + collision_rect.height();  // 玩家之前的底部位置

                    // 只有当玩家从上方穿过平台时才站在平台上
                    if (player_bottom >= platform_top && previous_player_bottom <= platform_top) {
                        corrected_y = platform_top - (collision_rect.y() + collision_rect.height()) + collision_rect.y();
                        return true;
                    }
                }
                // 对于地面平台，始终检测碰撞
                else if (platform->getType() == Platform::TerrainType::Ground) {
                    if (player_bottom >= platform_top && y() + collision_rect.y() + collision_rect.height() <= platform_top) {
                        corrected_y = platform_top - (collision_rect.y() + collision_rect.height()) + collision_rect.y();
                        return true;
                    }
                }
            }
        }
        // 向上跳跃时碰到平台底部y
        else if (velocity_y < 0) {
            // 只检测地面平台，忽略单向平台
            if (platform->getType() == Platform::TerrainType::Ground) {

                qreal player_top = new_y + collision_rect.y();
                qreal platform_bottom = platform_rect.y() + platform_rect.height();

                if (player_top <= platform_bottom && y() + collision_rect.y() >= platform_bottom) {
                    corrected_y = platform_bottom - collision_rect.y();
                    return true;
                }
            }
        }
    }
    return false;
}

// 检查水平方向碰撞
bool player::check_horizontal_collision(qreal new_x, qreal& corrected_x) const {
    // 空指针检查
    if (!scene()) return false;

    QRectF horizontal_test_rect = get_next_entity_rect(new_x, y());
    QList<QGraphicsItem *> items_at_new_x = scene()->items(horizontal_test_rect);

    QRectF collision_rect = get_collision_rect();

    for (QGraphicsItem *item: items_at_new_x) {
        Platform *platform = dynamic_cast<Platform *>(item);
        if (!platform) continue;

        if (platform->getType() == Platform::TerrainType::Wall) {
            corrected_x = x();
            return true;
        }
    }
    return false;
}

// 更新玩家物理状态
void player::update_physics(qreal delta_time) {
    Character::Stats stats = character_.getStats();

    // 应用重力
    if (!is_on_ground) {
        acceleration_y = stats.gravity;
    } else {
        acceleration_y = 0.0;
        velocity_y = 0.0;
    }

    // 更新速度
    velocity_x += acceleration_x * delta_time;
    velocity_y += acceleration_y * delta_time;

    // 更新朝向
    if (velocity_x > 0.1) {
        facing_right_ = true;
    } else if (velocity_x < -0.1) {
        facing_right_ = false;
    }

    // 更新攻击状态
    update_attack(delta_time);

    // 施加摩擦和限速
    if (acceleration_x == 0.0) {
        qreal friction_amount = stats.friction * delta_time;

        if (velocity_x > 0) {
            velocity_x -= friction_amount;
            if (velocity_x < 0) velocity_x = 0;
        } else if (velocity_x < 0) {
            velocity_x += friction_amount;
            if (velocity_x > 0) velocity_x = 0;
        }
    }

    // 限制最大速度
    if (velocity_x > stats.maxSpeed) velocity_x = stats.maxSpeed;
    if (velocity_x < -stats.maxSpeed) velocity_x = -stats.maxSpeed;

    // 跳跃逻辑
    if (is_jump_key_held && !jump_key_was_held_last_frame) {
        if (jumps_available > 0) {
            velocity_y = 0.0;
            velocity_y = stats.jumpVelocity;
            jumps_available--;
        }
    }

    // 更新位置
    qreal new_x = x() + velocity_x * delta_time;
    qreal new_y = y() + velocity_y * delta_time;

    // 碰撞检测和修正
    is_on_ground = false;
    bool landed_this_frame = false;

    // 垂直碰撞检测
    qreal corrected_y = new_y;
    if (check_vertical_collision(new_y, corrected_y)) {
        new_y = corrected_y;
        velocity_y = 0.0;
        acceleration_y = 0.0;
        is_on_ground = true;
        landed_this_frame = true;
    }

    // 水平碰撞检测
    qreal corrected_x = new_x;
    if (check_horizontal_collision(new_x, corrected_x)) {
        new_x = corrected_x;
        velocity_x = 0.0;
    }

    // 重置下落标志
    reset_drop_trigger();

    // 重置跳跃次数
    if (landed_this_frame) {
        jumps_available = max_jumps;
    }

    // 应用新位置
    setPos(new_x, new_y);

    // 重置状态
    jump_key_was_held_last_frame = is_jump_key_held;
    is_jump_key_held = false;
    acceleration_x = 0.0;
}

// 执行攻击动作
void player::attack() {
    if (is_dead()) return;

    if (attack_cooldown_timer_ <= 0.0 && !is_attacking_) {
        Character::Stats stats = character_.getStats();
        is_attacking_ = true;
        attack_timer_ = stats.attackDuration;
        attack_cooldown_timer_ = stats.attackCooldown;
    }
}

// 设置攻击按键状态
void player::set_attack_key(bool pressed) {
    if (pressed) {
        attack();
    }
}

// 玩家受到伤害
void player::take_damage(int damage) {
    if (is_dead()) return;

    health_ -= damage;
    if (health_ < 0) health_ = 0;

    // 击退效果
    if (!is_dead()) {
        velocity_x = facing_right_ ? -100.0 : 100.0;
        velocity_y = -50.0;
    }
}

// 获取攻击判定区域
QRectF player::get_attack_hitbox() const {
    if (!is_attacking_) return QRectF();

    QRectF collision_rect = get_collision_rect();
    Character::Stats stats = character_.getStats();
    qreal attack_x;

    if (facing_right_) {
        attack_x = x() + collision_rect.x() + collision_rect.width();
    } else {
        attack_x = x() + collision_rect.x() - stats.attackWidth;
    }

    qreal attack_y = y() + collision_rect.y() + collision_rect.height() / 2 - stats.attackHeight / 2;

    return QRectF(attack_x, attack_y, stats.attackWidth, stats.attackHeight);
}

// 更新攻击状态
void player::update_attack(qreal delta_time) {
    if (is_attacking_) {
        attack_timer_ -= delta_time;
        if (attack_timer_ <= 0.0) {
            is_attacking_ = false;
        }
    }

    if (attack_cooldown_timer_ > 0.0) {
        attack_cooldown_timer_ -= delta_time;
    }
}

// 玩家复活
void player::respawn() {
    health_ = max_health_;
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
}