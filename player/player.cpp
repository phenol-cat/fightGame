//
// Created by shu18 on 25-10-19.
//

#include "player.h"
#include "platform.h"
#include <QBrush>
#include <QPen>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPixmap>

player::player(qreal x, qreal y, int characterId, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, GameConstants::PLAYER_WIDTH, GameConstants::PLAYER_HEIGHT, parent), character_(Character::getCharacterById(characterId)){
    setPos(x, y);
    initial_x_ = x;
    initial_y_ = y;
    collision_rect_ = QRectF(0, 0, GameConstants::PLAYER_WIDTH, GameConstants::PLAYER_HEIGHT);

    Character::Stats stats = character_.getStats();
    max_health_ = stats.maxHealth;
    health_ = max_health_;
    attack_damage_ = stats.attackDamage;

    // 初始化精力
    max_energy_ = static_cast<float>(stats.maxEnergy);
    energy_ = max_energy_;
    energy_recovery_rate_ = static_cast<float>(stats.energyRecoveryRate);

    init_player();
}

// 初始化玩家外观
void player::init_player() {
    // 矩形仅用于碰撞，默认不绘制
    QColor color = character_.getColor();
    original_color_ = color;  // 保存原始颜色（用于无PNG回退）
    setBrush(Qt::NoBrush);
    setPen(Qt::NoPen);

    // 创建用于渲染PNG序列的子节点
    if (!sprite_item_) {
        sprite_item_ = new QGraphicsPixmapItem(this);
        sprite_item_->setZValue(1);
    }

}

// 更新防御状态颜色
void player::update_defend_color() {
    if (is_defending_ && !color_changed_) {
        // 进入防御状态，改变颜色
        if (sprite_item_) sprite_item_->setOpacity(0.7);
        else setBrush(QBrush(defend_color_));
        color_changed_ = true;
    } else if (!is_defending_ && color_changed_) {
        // 退出防御状态，恢复原始颜色
        if (sprite_item_) sprite_item_->setOpacity(1.0);
        else setBrush(QBrush(original_color_));
        color_changed_ = false;
    }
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

void player::move_left() {
    // 冲刺期间不能改变移动方向
    if (is_dashing_) {
        return;
    }

    Character::Stats stats = character_.getStats();
    qreal current_acceleration = stats.acceleration;

    // 防御状态下降低加速度
    if (is_defending_) {
        current_acceleration *= stats.defendMoveSpeedFactor;
    }

    acceleration_x = -current_acceleration;
}

void player::move_right() {
    // 冲刺期间不能改变移动方向
    if (is_dashing_) {
        return;
    }

    Character::Stats stats = character_.getStats();
    qreal current_acceleration = stats.acceleration;

    // 防御状态下降低加速度
    if (is_defending_) {
        current_acceleration *= stats.defendMoveSpeedFactor;
    }

    acceleration_x = current_acceleration;
}

// 向上跳跃
void player::move_up() {
    is_jump_key_held = true;
}

// 从单向平台下落
void player::move_down() {
    // 防御状态下不允许下落
    if (is_defending_) {
        return;
    }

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

    // 更新空中时间
    if (is_on_ground) {
        air_time_ = 0.0; // 在地面上时重置空中时间
    } else {
        air_time_ += delta_time; // 在空中时增加空中时间
    }

    // 应用重力（使用共享常量）
    if (!is_on_ground && !is_dashing_) {
        acceleration_y = GameConstants::SHARED_GRAVITY;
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

    // 更新冲刺状态
    update_dash(delta_time);

    // 更新受击硬直状态
    if (hit_stun_timer_ > 0.0) {
        hit_stun_timer_ -= delta_time;
        if (hit_stun_timer_ < 0.0) hit_stun_timer_ = 0.0;
    }

    // 更新精力值
    update_energy(delta_time);

    // 施加摩擦和限速
    if (acceleration_x == 0.0 && !is_dashing_) {  // 冲刺期间不受摩擦力影响
        //更新朝向时镜像PNG
        if (sprite_item_) {
            const QPixmap& px = sprite_item_->pixmap();
            // 以底边中点为原点，左右翻不会把脚抬起来
            sprite_item_->setTransformOriginPoint(px.width() / 2.0, px.height());

            // 仅左右镜像：X 轴 ±1，Y 轴固定 1
            QTransform t;
            t.scale(facing_right_ ? 1.0 : -1.0, 1.0);
            sprite_item_->setTransform(t);              // 替代 setScale(...)
        }

        // 施加摩擦和限速（不在冲刺状态下，使用共享摩擦力）
        if (acceleration_x == 0.0 && !is_dashing_) {  // ← 冲刺期间不受摩擦力影响
            qreal friction_amount = GameConstants::SHARED_FRICTION * delta_time;

            if (velocity_x > 0) {
                velocity_x -= friction_amount;
                if (velocity_x < 0) velocity_x = 0;
            } else if (velocity_x < 0) {
                velocity_x += friction_amount;
                if (velocity_x > 0) velocity_x = 0;
            }
        }

        // 限制最大速度
        if (!is_dashing_) {  // 冲刺期间不受最大速度限制
            qreal current_max_speed = stats.maxSpeed;

            // 防御状态下降低最大移动速度
            if (is_defending_) {
                current_max_speed *= stats.defendMoveSpeedFactor;
            }

            if (velocity_x > current_max_speed) velocity_x = current_max_speed;
            if (velocity_x < -current_max_speed) velocity_x = -current_max_speed;
        }

        // 跳跃逻辑
        if (is_jump_key_held && !jump_key_was_held_last_frame) {
            if (jumps_available > 0 && !is_dashing_ && !is_defending_) {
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

        // 推进角色序列帧动画
        update_animation(delta_time);

        // 重置状态
        jump_key_was_held_last_frame = is_jump_key_held;
        is_jump_key_held = false;
        acceleration_x = 0.0;
    }
}

// 消耗精力
void player::consume_energy(int amount) {
    if (amount <= 0) return;

    energy_ -= static_cast<float>(amount);
    if (energy_ <= 0.0f) {
        energy_ = 0.0f;
        // 精力耗尽，启动恢复延迟
        can_recover_energy_ = false;
        energy_recovery_delay_timer_ = ENERGY_RECOVERY_DELAY;
    }
}

// 恢复精力
void player::update_energy(qreal delta_time) {
    // 防御状态下不能恢复精力
    if (is_defending_) {
        return;
    }

    // 检查恢复延迟
    if (!can_recover_energy_) {
        energy_recovery_delay_timer_ -= delta_time;
        if (energy_recovery_delay_timer_ <= 0.0) {
            can_recover_energy_ = true;
            energy_recovery_delay_timer_ = 0.0;
        } else {
            return; // 还在延迟期内，不恢复精力
        }
    }

    // 正常恢复精力
    if (energy_ < max_energy_) {
        energy_accumulator_ += energy_recovery_rate_ * delta_time;

        // 当累积器达到1时，增加1点精力
        if (energy_accumulator_ >= 1.0f) {
            int increment = static_cast<int>(energy_accumulator_);
            energy_ += static_cast<float>(increment);
            energy_accumulator_ -= static_cast<float>(increment);

            if (energy_ > max_energy_) {
                energy_ = max_energy_;
            }
        }
    } else {
        energy_accumulator_ = 0.0f; // 精力已满时重置累积器
    }
}

// 执行攻击动作
void player::attack() {
    if (is_dead() || is_dashing_ || is_defending_) return;

    Character::Stats stats = character_.getStats();

    // 检查精力是否足够
    if (!has_enough_energy(stats.attackEnergyCost)) {
        return;
    }

    if (attack_cooldown_timer_ <= 0.0 && !is_attacking_) {
        Character::Stats stats = character_.getStats();
        is_attacking_ = true;
        attack_timer_ = stats.attackDuration;
        attack_cooldown_timer_ = stats.attackCooldown;

        // 消耗精力
        consume_energy(stats.attackEnergyCost);

        // 重置伤害判定标记
        has_dealt_damage_this_attack_ = false;
        // --- 新增：生成攻击特效序列帧节点并显示第一帧 ---
        if (!attack_sprite_item_) {
            attack_sprite_item_ = new QGraphicsPixmapItem(this);
            attack_sprite_item_->setZValue(2);
        }
        if (!frames_attack_.isEmpty()) {
            attack_anim_index_ = 0;
            attack_anim_timer_ = 0.0;
            const QPixmap &px = frames_attack_.first();
            attack_sprite_item_->setPixmap(px);
            attack_sprite_item_->setTransformOriginPoint(px.width()/2.0, px.height()); // 底边中点
            {
                QTransform t; t.scale(facing_right_ ? 1.0 : -1.0, 1.0);
                attack_sprite_item_->setTransform(t);
            }
            attack_sprite_item_->setPos(attack_fx_local_pos());
            attack_sprite_item_->setVisible(true);
        }
    }
}

// 获取是否可以在本次攻击中造成伤害
bool player::can_deal_damage_this_attack() const {
    return is_attacking_ && !has_dealt_damage_this_attack_;
}

// 标记本次攻击已造成伤害
void player::mark_damage_dealt_this_attack() {
    has_dealt_damage_this_attack_ = true;
}

// 设置攻击按键状态
void player::set_attack_key(bool pressed) {
    if (pressed) {
        attack();
    }
}

// 执行冲刺动作
void player::dash() {
    // 防御状态下不能冲刺
    if (is_defending_) {
        return;
    }

    if (is_dead() || is_dashing_ || is_in_hit_stun()) return;

    Character::Stats stats = character_.getStats();

    // 检查精力是否足够
    if (!has_enough_energy(stats.dashEnergyCost)) {
        return;
    }

    if (dash_cooldown_timer_ <= 0.0) {
        is_dashing_ = true;
        dash_timer_ = stats.dashDuration;
        dash_cooldown_timer_ = stats.dashCooldown;

        // 消耗精力
        consume_energy(stats.dashEnergyCost);

        // 计算冲刺速度：冲刺距离 / 冲刺持续时间
        qreal dash_velocity = stats.dashDistance / stats.dashDuration;
        velocity_x = facing_right_ ? dash_velocity : -dash_velocity;

        // 重置垂直速度，确保冲刺是水平的
        velocity_y = 0.0;

        // 冲刺期间重置其他可能影响速度的物理量
        acceleration_x = 0.0;
    }
}

// 设置冲刺按键状态
void player::set_dash_key(bool pressed) {
    if (pressed) {
        dash();
    }
}

// 设置防御状态
void player::set_defend(bool defending) {
    Character::Stats stats = character_.getStats();

    // 检查是否允许防御（使用共享的空中防御时间窗口）
    bool can_defend = (is_on_ground || air_time_ <= GameConstants::SHARED_DEFEND_AIR_ALLOWANCE) &&
                      !is_dead() &&
                      !is_dashing_ &&
                      !is_in_hit_stun();

    if (!can_defend) {
        // 不允许防御，强制取消防御状态
        if (is_defending_) {
            is_defending_ = false;
            update_defend_color();
        }
        return;
    }

    // 如果防御状态没有改变，则不做任何事
    if (is_defending_ == defending) {
        return;
    }

    // 如果要进入防御状态但精力为0，则不允许
    if (defending && energy_ <= 0.0f) {
        return;
    }

    is_defending_ = defending;
    update_defend_color(); // 更新颜色状态
}

// 玩家受到伤害
void player::take_damage(int damage) {
    if (is_dead()) return;

    Character::Stats stats = character_.getStats();
    int final_damage = damage;

    // 防御状态下伤害减免和精力消耗
    if (is_defending_) {
        final_damage = static_cast<int>(damage * stats.defendDamageReduction);

        // 防御状态下消耗精力（基于受到的伤害）
        int energy_cost = static_cast<int>(damage * stats.defendEnergyCostFactor);
        if (energy_cost > 0) {
            consume_energy(energy_cost);
        }

        // 如果精力不足，取消防御状态
        if (energy_ <= 0.0f) {
            is_defending_ = false;
            update_defend_color();
        }

        health_ -= final_damage;
        if (health_ < 0) health_ = 0;
        return;
    }

    health_ -= final_damage;
    if (health_ < 0) health_ = 0;

    // 击退效果（不在防御状态下）
    if (!is_dead() && !is_defending_) {
        velocity_x = facing_right_ ? -100.0 : 100.0;
        velocity_y = -50.0;
        hit_stun_timer_ = HIT_STUN_DURATION;
    }
}

// 更新攻击状态
void player::update_attack(qreal delta_time) {
    if (is_attacking_) {
        attack_timer_ -= delta_time;
        // --- 新增：攻击期间推进特效帧 ---
        if (attack_sprite_item_) {
            attack_anim_timer_ += delta_time;
            if (attack_anim_timer_ >= anim_interval_) {
                attack_anim_timer_ -= anim_interval_;
                if (!frames_attack_.isEmpty()) {
                    attack_anim_index_ = (attack_anim_index_ + 1) % frames_attack_.size();
                    const QPixmap &px = frames_attack_.at(attack_anim_index_);
                    attack_sprite_item_->setPixmap(px);
                    attack_sprite_item_->setTransformOriginPoint(px.width()/2.0, px.height());
                }
            }
            attack_sprite_item_->setPos(attack_fx_local_pos());
            {
                QTransform t; t.scale(facing_right_ ? 1.0 : -1.0, 1.0);
                attack_sprite_item_->setTransform(t);
            }
        }
        if (attack_timer_ <= 0.0) {
            is_attacking_ = false;
            // 攻击结束时重置伤害判定标记
            has_dealt_damage_this_attack_ = false;
            // --- 新增：销毁攻击特效节点并复位 ---
            if (attack_sprite_item_) {
                delete attack_sprite_item_;
                attack_sprite_item_ = nullptr;
            }
            attack_anim_index_ = 0;
            attack_anim_timer_ = 0.0;
        }
    }

    if (attack_cooldown_timer_ > 0.0) {
        attack_cooldown_timer_ -= delta_time;
    }
}

// 更新冲刺状态
void player::update_dash(qreal delta_time) {
    if (is_dashing_) {
        dash_timer_ -= delta_time;
        if (dash_timer_ <= 0.0) {
            is_dashing_ = false;
            // 冲刺结束后恢复正常速度限制
            Character::Stats stats = character_.getStats();
            if (velocity_x > stats.maxSpeed) velocity_x = stats.maxSpeed;
            if (velocity_x < -stats.maxSpeed) velocity_x = -stats.maxSpeed;
        } else {
            // 冲刺期间保持固定速度
        }
    }

    if (dash_cooldown_timer_ > 0.0) {
        dash_cooldown_timer_ -= delta_time;
    }
}

// 玩家复活
void player::respawn() {
    health_ = max_health_;
    energy_ = max_energy_; // 重置精力值
    setPos(initial_x_, initial_y_);

    // 重置精力恢复状态
    can_recover_energy_ = true;
    energy_recovery_delay_timer_ = 0.0;
    energy_accumulator_ = 0.0f; // 重置累积器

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
    has_dealt_damage_this_attack_ = false;

    // 重置冲刺状态
    is_dashing_ = false;
    dash_timer_ = 0.0;
    dash_cooldown_timer_ = 0.0;

    // 重置防御状态和颜色
    is_defending_ = false;
    if (color_changed_) {
        if (sprite_item_) sprite_item_->setOpacity(1.0);
        else setBrush(QBrush(original_color_));
        color_changed_ = false;
    }

    // 重置空中时间
    air_time_ = 0.0;

    // 重置受击硬直
    hit_stun_timer_ = 0.0;
}
//加载序列帧 & 动画更新 & 攻击特效定位
void player::load_sprite_sequence(const QStringList &idle, const QStringList &run, const QStringList &attack) {
    frames_idle_.clear();
    frames_run_.clear();
    frames_attack_.clear();

    // 目标显示尺寸：按你的角色宽高常量来（等比缩放）
    const QSize target(GameConstants::PLAYER_WIDTH, GameConstants::PLAYER_HEIGHT);

    // 工具：把文件列表加载为“等比缩小后的”帧序列（平滑）
    auto loadFrames = [&](const QStringList& paths, QVector<QPixmap>& out){
        out.clear();
        out.reserve(paths.size());
        for (const QString& p : paths) {
            QPixmap px(p);
            if (px.isNull()) continue;
            out.push_back(px.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    };

    loadFrames(idle,   frames_idle_);
    loadFrames(run,    frames_run_);
    loadFrames(attack, frames_attack_);

    if (!sprite_item_) {
        sprite_item_ = new QGraphicsPixmapItem(this);
        sprite_item_->setZValue(1); // 如需更靠前可改大一点，比如 100
    }

    const QPixmap *first = nullptr;
    if (!frames_idle_.isEmpty())      first = &frames_idle_.first();
    else if (!frames_run_.isEmpty())  first = &frames_run_.first();

    if (first) {
        sprite_item_->setPixmap(*first);

        // 原点放“底边中点”，镜像时脚不抬起
        sprite_item_->setTransformOriginPoint(first->width() / 2.0, first->height());

        // 仅左右镜像（X 轴 ±1，Y 轴固定 1）
        QTransform t;
        t.scale(facing_right_ ? 1.0 : -1.0, 1.0);
        sprite_item_->setTransform(t);

        sprite_item_->setPos(0, 0);
    }

    setBrush(Qt::NoBrush);
    setPen(Qt::NoPen);
}


QPointF player::attack_fx_local_pos() const {
    Character::Stats stats = character_.getStats();
    qreal attack_x_local = facing_right_
        ? (collision_rect_.x() + collision_rect_.width())
        : (collision_rect_.x() - stats.attackWidth);
    qreal attack_y_local = collision_rect_.y()
        + collision_rect_.height()/2.0 - stats.attackHeight/2.0;
    return QPointF(attack_x_local, attack_y_local);
}

void player::update_animation(qreal delta_time) {
    // 选取序列：攻击 > 跑步(地面且有速度) > 待机
    const QVector<QPixmap>* frames = nullptr;
    if (is_attacking_ && !frames_attack_.isEmpty()) {
        frames = &frames_attack_;
    } else if (qAbs(velocity_x) > 5.0 && is_on_ground && !frames_run_.isEmpty()) {
        frames = &frames_run_;
    } else if (!frames_idle_.isEmpty()) {
        frames = &frames_idle_;
    } else if (!frames_run_.isEmpty()) {
        frames = &frames_run_;
    }
    if (!sprite_item_ || !frames || frames->isEmpty()) return;

    anim_timer_ += delta_time;
    if (anim_timer_ >= anim_interval_) {
        anim_timer_ -= anim_interval_;
        anim_index_ = (anim_index_ + 1) % frames->size();
        const QPixmap &px = frames->at(anim_index_);
        sprite_item_->setPixmap(px);
        sprite_item_->setTransformOriginPoint(px.width()/2.0, px.height()); // 底边中点
        QTransform t;
        t.scale(facing_right_ ? 1.0 : -1.0, 1.0); // 仅水平翻转
        sprite_item_->setTransform(t);
        sprite_item_->setPos(0, 0);
    }
}