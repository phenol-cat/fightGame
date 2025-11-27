#include "player_entity.h"
#include "platform_entity.h"
#include "bullet_entity.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QDir>
#include <QObject>

// ==================== 工具函数 ====================
static void applySpriteTransform(QGraphicsPixmapItem* item,
                                       const QPixmap& px,
                                       bool facing_right,
                                       const QRectF& collision_rect) {
    if (!item || px.isNull()) return;

    const int w = px.width(), h = px.height();
    item->setPixmap(px);

    // 统一使用中心对齐 + 中心镜像
    item->setOffset(-w/2.0, -h/2.0);
    item->setTransformOriginPoint(0.0, 0.0);
    item->setTransform(QTransform().scale(facing_right ? 1.0 : -1.0, 1.0));

    // 对齐到碰撞框中心
    const QPointF center = collision_rect.center();
    item->setPos(center);
}

// ==================== 构造函数和初始化 ====================
player_entity::player_entity(qreal x, qreal y, int characterId, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, get_width(), get_height(), parent), character_(Character::getCharacterById(characterId)){
    setPos(x, y);
    initial_x_ = x;
    initial_y_ = y;
    collision_rect_ = QRectF(0, 0, get_width(), get_height());

    Character::Stats stats = character_.getStats();
    if (character_.getId() == 1) skill_locked_ = true;
    max_health_ = stats.maxHealth;
    health_ = max_health_;
    attack_damage_ = stats.attackDamage;

    // 初始化精力
    max_energy_ = static_cast<float>(stats.maxEnergy);
    energy_ = max_energy_;
    energy_recovery_rate_ = static_cast<float>(stats.energyRecoveryRate);

    // 初始化跳跃次数
    jumps_available = stats.maxJumps;

    // 初始化子弹列表
    active_bullets_.clear();

    init_player();
}

void player_entity::init_player() {
    // 矩形仅用于碰撞，默认不绘制
    setBrush(Qt::NoBrush);
    setPen(Qt::NoPen);

    // 创建用于渲染PNG序列的子节点
    if (!sprite_item_) {
        sprite_item_ = new QGraphicsPixmapItem(this);
        sprite_item_->setZValue(1);
    }
}

void player_entity::respawn() {
    Character::Stats stats = character_.getStats();

    // 重置强制释放冷却状态
    force_release_cooldown_ = false;
    force_release_cooldown_timer_ = 0.0;

    health_ = max_health_;
    energy_ = max_energy_;
    setPos(initial_x_, initial_y_);

    // 重置强化状态
    strengthened = false;
    strengthen_timer_ = 0.0;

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
    jumps_available = stats.maxJumps;

    // 重置蓄力状态
    if (is_charging_) {
        cancel_charging();
    }

    // 重置攻击状态
    is_attacking_ = false;
    attack_timer_ = 0.0;
    attack_cooldown_timer_ = 0.0;
    has_dealt_damage_this_attack_ = false;

    // 重置冲刺状态
    is_dashing_ = false;
    dash_timer_ = 0.0;
    dash_cooldown_timer_ = 0.0;

    // 重置技能状态
    using_skill = false;
    skill_timer = 0.0;
    skill_cooldown_timer = 0.0;

    // 重置防御状态和透明度
    is_defending_ = false;
    if (color_changed_) {
        if (sprite_item_) sprite_item_->setOpacity(1.0);
        color_changed_ = false;
    }

    // 重置空中时间
    air_time_ = 0.0;

    // 重置受击硬直
    hit_stun_timer_ = 0.0;

    // 重置技能使用动画状态
    is_skill_use_anim_playing_ = false;
    skill_use_anim_timer_ = 0.0;
    skill_use_anim_index_ = 0;

    // 重置动画状态
    anim_index_ = 0;
    anim_timer_ = 0.0;
    last_anim_state_ = AnimState::None;

    // 重置独立的攻击动画计时器
    body_attack_anim_index_ = 0;
    body_attack_anim_timer_ = 0.0;
    fx_attack_anim_index_ = 0;
    fx_attack_anim_timer_ = 0.0;
    body_attack_duration_ = 0.0;
    fx_attack_duration_ = 0.0;

    // 重置受击动画状态
    is_hit_anim_playing_ = false;
    hit_anim_timer_ = 0.0;
    hit_anim_index_ = 0;

    // 清理攻击特效 - 修改为从场景中移除
    if (attack_sprite_item_) {
        if (attack_sprite_item_->scene()) {
            attack_sprite_item_->scene()->removeItem(attack_sprite_item_);
        }
        delete attack_sprite_item_;
        attack_sprite_item_ = nullptr;
    }

    // 重置大山debuff状态 - 修复：添加 mountain_effected_ 重置
    mountain_effected_ = false;
    mountain_debuff_slow_ = false;
    mountain_debuff_no_jump_ = false;
    mountain_debuff_no_dash_ = false;
    mountain_debuff_timer_ = 0.0;
    original_max_speed_ = 0.0;

    // 重置透明度状态
    setOpacity(1.0);
    fade_state_ = FadeState::None;
}

// ==================== 生命值系统 ====================
void player_entity::take_damage(int damage) {
    if (is_dead()) return;

    Character::Stats stats = character_.getStats();
    int final_damage = damage;
    bool should_enter_hit_state = false; // 新增：是否进入受击状态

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

    // 只有单次伤害超过5才进入受击状态
    if (final_damage > 5) {
        should_enter_hit_state = true;
    }

    // 钢铁之躯在技能期间不会有受击硬直
    if (!is_dead() && !is_defending_ && should_enter_hit_state &&
        !(get_character_id() == 4 && using_skill)) {
        velocity_x = facing_right_ ? -100.0 : 100.0;
        velocity_y = -50.0;
        hit_stun_timer_ = stats.hitStunDuration;

        // 播放受击动画
        start_hit_animation();
        }
}

// ==================== 精力值系统 ====================
void player_entity::consume_energy(int amount) {
    if (amount <= 0) return;

    energy_ -= static_cast<float>(amount);
    if (energy_ <= 0.0f) {
        energy_ = 0.0f;
        // 精力耗尽，启动恢复延迟
        can_recover_energy_ = false;
        Character::Stats stats = character_.getStats();
        energy_recovery_delay_timer_ = stats.energyRecoveryDelay;
    }
}

void player_entity::update_energy(qreal delta_time) {
    // 精力恢复禁用状态
    if (is_energy_recovery_disabled_) {return;}
    // 防御状态下不能恢复精力
    if (is_defending_) {return;}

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

// ==================== 移动控制系统 ====================
void player_entity::accelerate_x(qreal acc) {
    acceleration_x += acc;
}

void player_entity::accelerate_y(qreal acc) {
    acceleration_y += acc;
}

void player_entity::set_v_x(qreal v_x) {
    velocity_x = v_x;
}

void player_entity::set_v_y(qreal v_y) {
    velocity_y = v_y;
}

void player_entity::set_acc_x(qreal acc_x) {
    acceleration_x = acc_x;
}

void player_entity::move_left() {
    Character::Stats stats = character_.getStats();
    qreal current_acceleration = stats.acceleration;

    // 铁牛在技能状态下减小加速度
    if (get_character_id() == 4 && using_skill) {
        current_acceleration *= 0.5;
    }

    // 防御状态下降低加速度
    if (is_defending_) {
        current_acceleration *= stats.defendMoveSpeedFactor;
    }

    acceleration_x = -current_acceleration;
}

void player_entity::move_right() {
    Character::Stats stats = character_.getStats();
    qreal current_acceleration = stats.acceleration;

    // 铁牛在技能状态下减小加速度
    if (get_character_id() == 4 && using_skill) {
        current_acceleration *= 0.5;
    }

    // 防御状态下降低加速度
    if (is_defending_) {
        current_acceleration *= stats.defendMoveSpeedFactor;
    }

    acceleration_x = current_acceleration;
}

void player_entity::move_up() {
    if (mountain_debuff_no_jump_) {
        return; // 禁止跳跃
    }
    is_jump_key_held = true;
}

void player_entity::move_down() {
    // 防御状态下不允许下落
    if (is_defending_) {
        return;
    }

    if (is_on_ground) {
        trigger_drop_ = true;
        is_on_ground = false; // 强制脱离地面，下一帧开始应用重力
    }
}

// ==================== 战斗系统 ====================
void player_entity::attack() {
    // 技能动画播放检查
    if (is_skill_use_anim_playing_) {
        return;
    }

    if (is_dead() || is_dashing_ || is_defending_) return;
    if (is_attack_disabled_) {return;}

    Character::Stats stats = character_.getStats();

    // 向日葵女皇强化状态下使用蓄力远程攻击
    if (get_character_id() == 1 && is_strengthened()) {
        return; // 蓄力期间不执行近战攻击逻辑
    }

    // 其他情况使用近战攻击
    if (attack_cooldown_timer_ <= 0.0 && !is_attacking_) {
        is_attacking_ = true;
        attack_timer_ = stats.attackDuration;

        // 动态计算攻击动画每帧时长
        if (!frames_attack_.isEmpty()) {
            body_attack_frame_duration_ = stats.attackDuration / frames_attack_.size();
        } else {
            body_attack_frame_duration_ = 0.0;
        }

        // 动态计算攻击特效每帧时长
        if (!frames_attack_fx_.isEmpty()) {
            fx_attack_frame_duration_ = stats.attackDuration / frames_attack_fx_.size();
        } else {
            fx_attack_frame_duration_ = 0.0;
        }

        attack_cooldown_timer_ = stats.attackCooldown;
        consume_energy(stats.attackEnergyCost);
        has_dealt_damage_this_attack_ = false;

        // 重置动画状态
        body_attack_anim_index_ = 0;
        body_attack_anim_timer_ = 0.0;
        fx_attack_anim_index_ = 0;
        fx_attack_anim_timer_ = 0.0;

        // 创建攻击特效 - 修改为场景的直接子项
        if (!attack_sprite_item_) {
            attack_sprite_item_ = new QGraphicsPixmapItem();
            attack_sprite_item_->setZValue(1000);  // 设置非常高的固定层级，确保在最上面

            // 添加到场景而不是作为玩家子项
            if (scene()) {
                scene()->addItem(attack_sprite_item_);
            }
        }

        // 初始化特效显示
        if (!frames_attack_fx_.isEmpty()) {
            const QPixmap &px = frames_attack_fx_.first();
            const int w = px.width(), h = px.height();
            attack_sprite_item_->setPixmap(px);
            attack_sprite_item_->setOffset(-w/2.0, -h/2.0);
            attack_sprite_item_->setTransformOriginPoint(0.0, 0.0);
            attack_sprite_item_->setTransform(QTransform().scale(facing_right_ ? 1.0 : -1.0, 1.0));

            // 设置位置：将局部坐标转换为场景坐标
            QPointF topLeft = attack_fx_local_pos();
            QPointF center  = topLeft + QPointF(stats.attackWidth/2.0,
                                                    stats.attackHeight/2.0);
            QPointF scenePos = mapToScene(center);
            attack_sprite_item_->setPos(scenePos);
            attack_sprite_item_->setVisible(true);
        }
    }
}

void player_entity::dash() {
    // 技能动画播放检查
    if (is_skill_use_anim_playing_) {
        return;
    }

    if (is_defending_ || mountain_debuff_no_dash_) {
        return;
    }

    if (is_dead() || is_dashing_ || is_in_hit_stun()) return;

    // 藏狐在技能期间使用瞬移不消耗精力
    bool is_fox_in_skill = (get_character_id() == 0 && is_using_skill());

    Character::Stats stats = character_.getStats();

    // 铁牛在技能状态下的特殊冲刺逻辑
    if (get_character_id() == 4 && using_skill) {
        // 技能状态下冲刺键改为增加固定速度
        qreal speed_increment = 300.0; // 固定速度增加值
        qreal new_velocity_x = velocity_x + (facing_right_ ? speed_increment : -speed_increment);

        // 应用现有的速度上限逻辑
        qreal current_max_speed = stats.maxSpeed;

        // 设置速度
        velocity_x = new_velocity_x;
        return;
    }

    // 如果是藏狐在技能期间，跳过精力检查
    if (!is_fox_in_skill && !has_enough_energy(stats.dashEnergyCost)) {
        return;
    }

    if (dash_cooldown_timer_ <= 0.0) {
        is_dashing_ = true;
        dash_timer_ = stats.dashDuration;
        dash_cooldown_timer_ = stats.dashCooldown;

        // 藏狐在技能期间使用瞬移不消耗精力
        if (!is_fox_in_skill) {
            consume_energy(stats.dashEnergyCost);
        }

        qreal dash_velocity = stats.dashDistance / stats.dashDuration;
        velocity_x = facing_right_ ? dash_velocity : -dash_velocity;
        velocity_y = 0.0;
        acceleration_x = 0.0;
    }
}

void player_entity::use_skill() {
    if (is_dead() || is_dashing() || is_defending() || is_in_hit_stun() ||
        is_locked() || is_strengthened() || is_attacking() || is_skill_use_anim_playing_) return;

    Character::Stats stats = character_.getStats();
    if (!has_enough_energy(stats.skillEnergyCost)) {
        return;
    }

    if (skill_cooldown_timer <= 0.0 && !using_skill) {
        using_skill = true;
        skill_timer = stats.skillDuration;
        skill_cooldown_timer = stats.skillCooldown;
        consume_energy(stats.skillEnergyCost);

        // 向日葵女皇：播放技能动画，然后设置强化状态
        if (get_character_id() == 1) {
            start_skill_use_animation();
        }
    }
}

void player_entity::set_defend(bool defending) {
    // 技能动画播放检查
    if (is_skill_use_anim_playing_) {
        return;
    }

    // 检查是否允许防御
    bool can_defend = (is_on_ground || air_time_ <= GameConstants::SHARED_AIR_ALLOWANCE) && !is_dead() && !is_dashing_ && !is_in_hit_stun();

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
    update_defend_color(); // 更新透明度状态
}

void player_entity::set_invincible(bool invincible) {
    is_invincible_ = invincible;
}

void player_entity::gain_energy() {
    if (skill_locked_ || !strengthened) attack_energy_++;
    if (attack_energy_ == 4) skill_locked_ = false;
}

void player_entity::strengthen() {
    strengthened = true;
}

// ==================== 攻击伤害判定 ====================
bool player_entity::can_deal_damage_this_attack() const {
    return is_attacking_ && !has_dealt_damage_this_attack_;
}

void player_entity::mark_damage_dealt_this_attack() {
    has_dealt_damage_this_attack_ = true;
}

bool player_entity::can_deal_damage_this_skill() const {
    return using_skill && !has_dealt_damage_this_skill_;
}

void player_entity::mark_damage_dealt_this_skill() {
    has_dealt_damage_this_skill_ = true;
}

// ==================== 子弹系统 ====================
void player_entity::shootBullet() {
    Character::Stats stats = character_.getStats();

    // 设置子弹尺寸 - 根据角色属性调整
    QSize bulletSize;

    // 向日葵女皇的子弹使用攻击范围作为尺寸参考
    if (get_character_id() == 1 && is_strengthened()) {
        // 使用角色的攻击宽度和高度作为子弹尺寸
        bulletSize = QSize(40, 40);
    } else {
        bulletSize = QSize(20, 20);
    }

    // 计算发射位置 - 从角色前方发射
    QPointF startPos;
    if (facing_right_) {
        // 面向右时，从角色右侧发射
        startPos = pos() + QPointF(get_width(), get_height() / 2 - bulletSize.height() / 2);
    } else {
        // 面向左时，从角色左侧发射
        startPos = pos() + QPointF(0, get_height() / 2 - bulletSize.height() / 2);
    }

    QPointF direction = facing_right_ ? QPointF(1, 0) : QPointF(-1, 0);

    // 创建子弹
    BulletEntity* bullet = new BulletEntity(this, startPos, direction);

    bullet->setBulletSize(bulletSize);

    // 如果是向日葵女皇且处于强化状态，设置攻击特效动画
    if (get_character_id() == 1 && is_strengthened() && !frames_attack_fx_.isEmpty()) {
        bullet->setAnimationFrames(frames_attack_fx_);

        // 设置动画间隔与攻击动画一致
        qreal frameDuration = stats.attackDuration / frames_attack_fx_.size();
        bullet->setAnimationInterval(frameDuration * 1000); // 转换为毫秒
    }

    // 添加到场景
    if (scene()) {
        scene()->addItem(bullet);

        // 使用槽函数代替信号连接
        connect(bullet, &BulletEntity::bulletHit, this, &player_entity::handleBulletHit);
        connect(bullet, &BulletEntity::bulletExpired, this, &player_entity::handleBulletExpired);

        active_bullets_.append(bullet);
        bullet->launch();
    }
}

void player_entity::handleBulletHit(player_entity* target, int damage) {
    if (target && !target->is_dead()) {
        target->take_damage(damage);
    }
}

void player_entity::handleBulletExpired(BulletEntity* bullet) {
    if (bullet) {
        active_bullets_.removeAll(bullet);
        if (bullet == charging_bullet_) {
            charging_bullet_ = nullptr;
        }
    }
}

// ==================== 蓄力系统 ====================
void player_entity::start_charging() {
    // 检查是否在强制释放冷却期内
    if (force_release_cooldown_) {
        return;
    }

    // 技能动画播放检查
    if (is_skill_use_anim_playing_) {
        return;
    }

    if (is_charging_ || !has_enough_energy(1)) return;

    is_charging_ = true;
    charge_timer_ = 0.0;

    // 使用修正后的位置计算
    QPointF local_offset = calculate_charging_bullet_position();
    QPointF startPos = pos() + local_offset;
    QPointF direction = facing_right_ ? QPointF(1, 0) : QPointF(-1, 0);

    charging_bullet_ = new BulletEntity(this, startPos, direction);
    charging_bullet_->setBulletSize(min_bullet_size_);
    charging_bullet_->setDamage(min_charge_damage_);

    // 设置子弹为蓄力状态（不发射）
    charging_bullet_->setChargingState(true);

    // 添加到场景但不发射
    if (scene()) {
        scene()->addItem(charging_bullet_);
    }
}

void player_entity::update_charging(qreal delta_time) {
    if (!is_charging_ || !charging_bullet_) return;

    // 先检查强化状态是否即将结束
    if (is_strengthened() && strengthen_timer_ < 0.2) {
        release_charged_attack(true);
        return;
    }

    // 然后检查精力
    float energy_cost = charge_energy_cost_rate_ * delta_time;
    if (!has_enough_energy(static_cast<int>(energy_cost))) {
        release_charged_attack(false);
        return;
    }

    consume_energy(static_cast<int>(energy_cost));

    // 检查其他结束条件
    if (!is_strengthened()) {
        release_charged_attack(false);
        return;
    }

    // 更新蓄力时间
    charge_timer_ += delta_time;
    if (charge_timer_ > max_charge_time_) {
        charge_timer_ = max_charge_time_;
    }

    // 计算蓄力比例
    float charge_ratio = charge_timer_ / max_charge_time_;

    // 更新子弹大小
    QSize new_size;
    new_size.setWidth(min_bullet_size_.width() +
                     (max_bullet_size_.width() - min_bullet_size_.width()) * charge_ratio);
    new_size.setHeight(min_bullet_size_.height() +
                      (max_bullet_size_.height() - min_bullet_size_.height()) * charge_ratio);
    charging_bullet_->setBulletSize(new_size);

    // 更新子弹伤害
    int new_damage = min_charge_damage_ +
                    (max_charge_damage_ - min_charge_damage_) * charge_ratio;
    charging_bullet_->setDamage(new_damage);

    // 更新子弹位置
    QPointF local_offset = calculate_charging_bullet_position();
    QPointF new_pos = pos() + local_offset;
    charging_bullet_->setPos(new_pos);

    // 按时间循环播放动画
    if (!frames_attack_fx_.isEmpty()) {
        // 定义动画播放速度（秒/帧）
        static constexpr qreal ANIMATION_FRAME_RATE = 0.1;

        // 更新动画计时器
        static qreal animation_timer = 0.0;
        animation_timer += delta_time;

        // 计算当前帧索引
        int frame_index = static_cast<int>(animation_timer / ANIMATION_FRAME_RATE) % frames_attack_fx_.size();

        // 缩放特效帧到当前子弹尺寸
        QPixmap frame = frames_attack_fx_.at(frame_index);
        frame = frame.scaled(new_size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        charging_bullet_->setPixmap(frame);
        charging_bullet_->updateTransformOrigin();
    }
}

QPointF player_entity::calculate_charging_bullet_position() {
    // 获取碰撞框
    QRectF collision_rect = get_collision_rect();

    // 获取子弹当前尺寸
    QSize bullet_size;
    if (charging_bullet_) {
        bullet_size = charging_bullet_->getBulletSize();
    } else {
        bullet_size = min_bullet_size_;
    }

    qreal offset_x;
    if (facing_right_) {
        // 面向右时：子弹左上角在碰撞框右侧边界
        offset_x = collision_rect.width();
    } else {
        // 面向左时：子弹左上角在碰撞框左侧边界外一个子弹宽度的距离
        offset_x = -bullet_size.width();
    }

    // 垂直方向：居中于碰撞框（与近战特效相同的计算方式）
    qreal offset_y = collision_rect.y() +
                    (collision_rect.height() - bullet_size.height()) / 2.0;

    // 返回相对于玩家位置的局部坐标
    return QPointF(offset_x, offset_y);
}

void player_entity::release_charged_attack(bool is_force_release) {
    if (!is_charging_ || !charging_bullet_) return;

    // 如果是强制释放，设置冷却时间
    if (is_force_release) {
        force_release_cooldown_ = true;
        force_release_cooldown_timer_ = FORCE_RELEASE_COOLDOWN;
    }

    // 设置子弹为发射状态
    charging_bullet_->setChargingState(false);
    charging_bullet_->setDamageInterval(1.0);

    // 确保子弹有正确的贴图
    if (charging_bullet_->pixmap().isNull() && !frames_attack_fx_.isEmpty()) {
        QPixmap default_frame = frames_attack_fx_.first();
        QSize bullet_size = charging_bullet_->getBulletSize();
        default_frame = default_frame.scaled(bullet_size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        charging_bullet_->setPixmap(default_frame);
        charging_bullet_->updateTransformOrigin();
    }

    // 发射子弹
    QPointF direction = facing_right_ ? QPointF(1, 0) : QPointF(-1, 0);
    charging_bullet_->setDirection(direction);
    charging_bullet_->launch();

    // 添加到活动子弹列表
    active_bullets_.append(charging_bullet_);

    // 连接信号
    connect(charging_bullet_, &BulletEntity::bulletHit, this, &player_entity::handleBulletHit);
    connect(charging_bullet_, &BulletEntity::bulletExpired, this, &player_entity::handleBulletExpired);

    // 重置状态
    is_charging_ = false;
    charge_timer_ = 0.0;
    charging_bullet_ = nullptr;
}

void player_entity::release_charged_attack() {
    release_charged_attack(false);
}

void player_entity::cancel_charging() {
    if (!is_charging_ || !charging_bullet_) return;

    // 移除子弹
    if (charging_bullet_->scene()) {
        charging_bullet_->scene()->removeItem(charging_bullet_);
    }
    delete charging_bullet_;

    // 重置状态
    is_charging_ = false;
    charge_timer_ = 0.0;
    charging_bullet_ = nullptr;
}

// ==================== 物理和状态更新 ====================
void player_entity::update_physics(qreal delta_time) {

    // 更新强制释放冷却计时器
    if (force_release_cooldown_) {
        force_release_cooldown_timer_ -= delta_time;
        if (force_release_cooldown_timer_ <= 0.0) {
            force_release_cooldown_ = false;
            force_release_cooldown_timer_ = 0.0;
        }
    }

    // 更新debuff计时器
    update_mountain_debuff(delta_time);

    Character::Stats stats = character_.getStats();

    // 更新蓄力状态
    if (is_charging_) {
        update_charging(delta_time);
    }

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

    // 限制垂直速度
    if (velocity_y > GameConstants::SHARED_MAX_VERTICAL_SPEED) {
        velocity_y = GameConstants::SHARED_MAX_VERTICAL_SPEED;
    } else if (velocity_y < -GameConstants::SHARED_MAX_VERTICAL_SPEED) {
        velocity_y = -GameConstants::SHARED_MAX_VERTICAL_SPEED;
    }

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

    // 更新技能状态
    update_skill(delta_time);

    // 更新技能禁用计时器
    if (is_attack_disabled_ && attack_disable_timer_ > 0.0) {
        attack_disable_timer_ -= delta_time;
        if (attack_disable_timer_ <= 0.0) {
            is_attack_disabled_ = false;
        }
    }

    if (is_energy_recovery_disabled_ && energy_recovery_disable_timer_ > 0.0) {
        energy_recovery_disable_timer_ -= delta_time;
        if (energy_recovery_disable_timer_ <= 0.0) {
            is_energy_recovery_disabled_ = false;
        }
    }

    // 更新受击硬直状态
    if (hit_stun_timer_ > 0.0) {
        hit_stun_timer_ -= delta_time;
        if (hit_stun_timer_ < 0.0) hit_stun_timer_ = 0.0;
    }

    // 更新精力值
    update_energy(delta_time);

    // 施加摩擦
    if (acceleration_x == 0.0) {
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
    bool shouldLimitSpeed = true;
    qreal current_max_speed = stats.maxSpeed;

    // 冲刺期间不受速度限制
    if (is_dashing_) {
        shouldLimitSpeed = false;
    }
    // 钢铁之躯在技能期间使用更高的速度上限
    else if (using_skill && get_character_id() == 4) {
        // 使用技能系统管理的速度上限
        shouldLimitSpeed = false; // 技能系统会单独管理速度上限
    }

    // 只在需要限制速度时应用限制
    if (shouldLimitSpeed) {
        // 应用大山debuff减速效果
        if (mountain_debuff_slow_) {
            current_max_speed *= 0.1;
        }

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
            // 检查精力
            if (has_enough_energy(stats.jumpEnergyCost)) {
                velocity_y = 0.0;
                velocity_y = stats.jumpVelocity;
                jumps_available--;

                // 消耗精力
                consume_energy(stats.jumpEnergyCost);
            }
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
        jumps_available = stats.maxJumps;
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

void player_entity::update_attack(qreal delta_time) {
    Character::Stats stats = character_.getStats();

    if (!is_attacking_) {
        if (attack_cooldown_timer_ > 0.0)
            attack_cooldown_timer_ -= delta_time;
        return;
    }

    attack_timer_ -= delta_time;

    // 更新特效动画
    // 远程攻击没有攻击特效，其他情况正常处理
    bool is_ranged_attack = (get_character_id() == 1 && is_strengthened());

    if (!is_ranged_attack && attack_sprite_item_ && !frames_attack_fx_.isEmpty() && fx_attack_frame_duration_ > 0.0) {
        fx_attack_anim_timer_ += delta_time;
        while (fx_attack_anim_timer_ >= fx_attack_frame_duration_ && fx_attack_anim_index_ < frames_attack_fx_.size() - 1) {
            fx_attack_anim_timer_ -= fx_attack_frame_duration_;
            fx_attack_anim_index_++;

            const QPixmap &px = frames_attack_fx_.at(fx_attack_anim_index_);
            const int w = px.width(), h = px.height();

            attack_sprite_item_->setPixmap(px);
            attack_sprite_item_->setOffset(-w/2.0, -h/2.0);
            attack_sprite_item_->setTransformOriginPoint(0.0, 0.0);
            attack_sprite_item_->setTransform(QTransform().scale(
                facing_right_ ? 1.0 : -1.0, 1.0));
        }

        // 更新特效位置 - 修改为场景坐标
        QPointF topLeft = attack_fx_local_pos();
        QPointF center  = topLeft + QPointF(stats.attackWidth/2.0,
                                            stats.attackHeight/2.0);
        QPointF scenePos = mapToScene(center);
        attack_sprite_item_->setPos(scenePos);
    }

    // 更新本体攻击动画进度
    if (body_attack_frame_duration_ > 0.0) {
        body_attack_anim_timer_ += delta_time;

        // 根据当前状态选择合适的动画帧数
        int max_frames = 0;
        if (get_character_id() == 1 && is_strengthened() && !frames_skill_attack_.isEmpty()) {
            max_frames = frames_skill_attack_.size();
        } else if (!frames_attack_.isEmpty()) {
            max_frames = frames_attack_.size();
        }

        while (body_attack_anim_timer_ >= body_attack_frame_duration_ &&
               body_attack_anim_index_ < max_frames - 1 && max_frames > 0) {
            body_attack_anim_timer_ -= body_attack_frame_duration_;
            body_attack_anim_index_++;
        }
    }

    // 攻击结束
    if (attack_timer_ <= 0.0) {
        is_attacking_ = false;
        has_dealt_damage_this_attack_ = false;

        // 清理攻击特效（仅近战攻击需要）- 修改为从场景中移除
        if (!is_ranged_attack && attack_sprite_item_) {
            if (attack_sprite_item_->scene()) {
                attack_sprite_item_->scene()->removeItem(attack_sprite_item_);
            }
            delete attack_sprite_item_;
            attack_sprite_item_ = nullptr;
        }

        // 重置所有动画状态
        body_attack_anim_index_ = 0;
        body_attack_anim_timer_ = 0.0;
        fx_attack_anim_index_ = 0;
        fx_attack_anim_timer_ = 0.0;
        body_attack_frame_duration_ = 0.0;
        fx_attack_frame_duration_ = 0.0;
    }

    if (attack_cooldown_timer_ > 0.0)
        attack_cooldown_timer_ -= delta_time;
}

void player_entity::update_dash(qreal delta_time) {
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

void player_entity::update_skill(qreal delta_time) {
    int id = get_character_id();

    // 更新向日葵女皇的强化状态计时器
    if (id == 1 && strengthened) {
        // 如果正在播放技能动画，不减少强化计时器
        if (!is_skill_use_anim_playing_) {
            strengthen_timer_ -= delta_time;
        }
        if (strengthen_timer_ <= 0.0) {
            strengthened = false;
            strengthen_timer_ = 0.0;
        }
    }

    // 藏狐技能结束时透明度重置
    if (id == 0 && using_skill && skill_timer <= 0.0) {
        setFadeState(FadeState::None);
        setOpacity(1.0);
    }

    if (using_skill) {
        skill_timer -= delta_time;
        if (skill_timer <= 0.0) {
            using_skill = false;
            switch (id) {
                case 0:
                    // 透明度被重置
                    setFadeState(FadeState::None);
                    setOpacity(1.0);
                    break;
                case 1:
                    break;
                case 2:
                    break;
                case 3:
                    break;
                case 4:
                    has_dealt_damage_this_skill_ = false;
                    break;
                default:
                    break;
            }
        }
    }
    if (skill_cooldown_timer > 0.0) {
        skill_cooldown_timer -= delta_time;
    }
}

// ==================== 碰撞系统 ====================
void player_entity::set_collision_rect(const QRectF& rect) {
    collision_rect_ = rect;
}

QRectF player_entity::get_collision_rect() const {
    return collision_rect_;
}

QRectF player_entity::get_next_entity_rect(qreal new_x, qreal new_y) const {
    QRectF collision_rect = get_collision_rect();
    return QRectF(new_x + collision_rect.x(), new_y + collision_rect.y(),
                  collision_rect.width(), collision_rect.height());
}

bool player_entity::check_vertical_collision(qreal new_y, qreal& corrected_y) const {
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

bool player_entity::check_horizontal_collision(qreal new_x, qreal& corrected_x) const {
    // 空指针检查
    if (!scene()) return false;

    QRectF horizontal_test_rect = get_next_entity_rect(new_x, y());
    QList<QGraphicsItem *> items_at_new_x = scene()->items(horizontal_test_rect);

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

// ==================== 动画系统 ====================
void player_entity::load_sprite_sequence(const QStringList &idle, const QStringList &run, const QStringList &attack) {
    frames_idle_.clear();
    frames_run_.clear();
    frames_attack_.clear();
    frames_idle_fx_.clear(); // 清空待机特效帧

    // 目标显示尺寸：使用角色自身的尺寸
    const QSize target(get_width(), get_height());

    // 工具：把文件列表加载为"等比缩小后的"帧序列（平滑）
    auto loadFrames = [&](const QStringList& paths, QVector<QPixmap>& out){
        out.clear();
        out.reserve(paths.size());
        for (const QString& p : paths) {
            QPixmap px(p);
            if (px.isNull()) continue;
            out.push_back(px.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        }
    };

    loadFrames(idle, frames_idle_fx_);
    loadFrames(run, frames_run_);
    loadFrames(attack, frames_attack_);

    if (!sprite_item_) {
        sprite_item_ = new QGraphicsPixmapItem(this);
        sprite_item_->setZValue(1);
    }

    // 使用待机特效帧的第一帧作为初始显示
    const QPixmap *first = nullptr;
    if (!frames_idle_fx_.isEmpty()) {
        first = &frames_idle_fx_.first();
    } else if (!frames_run_.isEmpty()) {
        first = &frames_run_.first();
    }

    if (first) {
        applySpriteTransform(sprite_item_, *first, facing_right_, collision_rect_);
    }

    setBrush(Qt::NoBrush);
    setPen(Qt::NoPen);
}

void player_entity::load_attack_fx_sequence(const QStringList &fxFrames)
{
    frames_attack_fx_.clear();
    Character::Stats stats = character_.getStats();
    const QSize target(stats.attackWidth, stats.attackHeight);

    for (const QString &path : fxFrames) {
        QPixmap px(path);
        if (px.isNull()) continue;
        frames_attack_fx_.push_back(
            px.scaled(target,
                      Qt::IgnoreAspectRatio,
                      Qt::SmoothTransformation)
        );
    }
}

void player_entity::load_defend_frame(const QString& defendFramePath) {
    QPixmap px(defendFramePath);
    if (!px.isNull()) {
        frame_defend_ = px.scaled(QSize(get_width(), get_height()),
                                Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
}

void player_entity::load_air_frames(const QString& air1Dir, const QString& air2Dir, const QString& air3Dir, const QString& air4Dir, const QString& air5Dir) {
    auto pickScaled = [&](const QString& dirPath) -> QPixmap {
        QDir d(dirPath);
        if (!d.exists()) return {};
        QStringList files = d.entryList({"*.png","*.PNG"}, QDir::Files, QDir::Name);
        if (files.isEmpty()) return {};
        QPixmap px(dirPath + "/" + files.first());
        if (px.isNull()) return {};
        return px.scaled(QSize(get_width(), get_height()), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    };

    frame_air1_ = pickScaled(air1Dir);
    frame_air2_ = pickScaled(air2Dir);
    frame_air3_  = pickScaled(air3Dir);
    frame_air4_ = pickScaled(air4Dir);
    frame_air5_ = pickScaled(air5Dir);
}

void player_entity::load_skill_use_frames(const QStringList &skillFrames) {
    frames_skill_use_.clear();

    const QSize target(get_width(), get_height());

    for (const QString &path : skillFrames) {
        QPixmap px(path);
        if (px.isNull()) continue;
        frames_skill_use_.push_back(px.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }

    // 设置每帧持续时间
    if (!frames_skill_use_.isEmpty()) {
        skill_use_frame_duration_ = 1.0 / frames_skill_use_.size();
    }
}

void player_entity::start_skill_use_animation() {
    if (frames_skill_use_.isEmpty()) return;

    is_skill_use_anim_playing_ = true;
    skill_use_anim_timer_ = 0.0;
    skill_use_anim_index_ = 0;

    // 重置动画状态，确保技能动画能够立即显示
    last_anim_state_ = AnimState::None;
}

void player_entity::update_skill_use_animation(qreal delta_time) {
    if (!is_skill_use_anim_playing_) return;

    skill_use_anim_timer_ += delta_time;

    // 更新动画帧
    if (skill_use_frame_duration_ > 0.0 && skill_use_anim_timer_ >= skill_use_frame_duration_) {
        skill_use_anim_timer_ = 0.0;
        skill_use_anim_index_++;

        // 动画播放完毕
        if (skill_use_anim_index_ >= frames_skill_use_.size()) {
            is_skill_use_anim_playing_ = false;
            skill_use_anim_index_ = 0;

            // 动画播放完毕后才设置强化状态
            if (get_character_id() == 1 && using_skill) {
                strengthened = true;
                strengthen_timer_ = get_stats().skillDuration;
            }
            return;
        }

        // 应用当前技能动画帧
        if (sprite_item_) {
            applySpriteTransform(sprite_item_, frames_skill_use_.at(skill_use_anim_index_), facing_right_, collision_rect_);
        }
    }
}

void player_entity::load_skill_animations(const QStringList &skillIdle, const QStringList &skillRun, const QStringList &skillAttack) {
    frames_skill_idle_.clear();
    frames_skill_run_.clear();
    frames_skill_attack_.clear();

    const QSize target(get_width(), get_height());

    auto loadFrames = [&](const QStringList& paths, QVector<QPixmap>& out){
        out.clear();
        out.reserve(paths.size());
        for (const QString& p : paths) {
            QPixmap px(p);
            if (px.isNull()) continue;
            out.push_back(px.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        }
    };

    loadFrames(skillIdle, frames_skill_idle_);
    loadFrames(skillRun, frames_skill_run_);
    loadFrames(skillAttack, frames_skill_attack_);
}

void player_entity::load_skill_air_frames(const QString &skillAir1Dir, const QString &skillAir2Dir, const QString &skillAir3Dir, const QString &skillAir4Dir, const QString &skillAir5Dir) {
    auto pickScaled = [&](const QString& dirPath) -> QPixmap {
        QDir d(dirPath);
        if (!d.exists()) return {};
        QStringList files = d.entryList({"*.png","*.PNG"}, QDir::Files, QDir::Name);
        if (files.isEmpty()) return {};
        QPixmap px(dirPath + "/" + files.first());
        if (px.isNull()) return {};
        return px.scaled(QSize(get_width(), get_height()), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    };

    frame_skill_air1_ = pickScaled(skillAir1Dir);
    frame_skill_air2_ = pickScaled(skillAir2Dir);
    frame_skill_air3_ = pickScaled(skillAir3Dir);
    frame_skill_air4_ = pickScaled(skillAir4Dir);
    frame_skill_air5_ = pickScaled(skillAir5Dir);
}

void player_entity::load_skill_defend_frame(const QString& skillDefendFramePath) {
    QPixmap px(skillDefendFramePath);
    if (!px.isNull()) {
        frame_skill_defend_ = px.scaled(QSize(get_width(), get_height()),
                                Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
}

void player_entity::load_hit_frames(const QStringList &hitFrames) {
    frames_hit_.clear();

    const QSize target(get_width(), get_height());

    for (const QString &path : hitFrames) {
        QPixmap px(path);
        if (px.isNull()) continue;
        frames_hit_.push_back(px.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }

    if (frames_hit_.size() == 1) {
        hit_frame_duration_ = get_stats().hitStunDuration;
    } else if (!frames_hit_.isEmpty()) {
        hit_frame_duration_ = get_stats().hitStunDuration / frames_hit_.size();
    }
}

void player_entity::load_skill_hit_frames(const QStringList &skillHitFrames) {
    frames_skill_hit_.clear();

    const QSize target(get_width(), get_height());

    for (const QString &path : skillHitFrames) {
        QPixmap px(path);
        if (px.isNull()) continue;
        frames_skill_hit_.push_back(px.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
}

void player_entity::start_hit_animation() {
    if (frames_hit_.isEmpty() && frames_skill_hit_.isEmpty()) return;

    is_hit_anim_playing_ = true;
    hit_anim_timer_ = 0.0;
    hit_anim_index_ = 0;

    // 重置动画状态，确保受击动画能够立即显示
    last_anim_state_ = AnimState::None;
}

void player_entity::update_hit_animation(qreal delta_time) {
    if (!is_hit_anim_playing_) return;

    hit_anim_timer_ += delta_time;

    // 检查是否还在受击硬直时间内
    if (hit_stun_timer_ <= 0.0) {
        is_hit_anim_playing_ = false;
        return;
    }

    // 获取可用的受击动画帧 - 根据强化状态选择
    const QVector<QPixmap>* hit_frames = nullptr;
    if (is_strengthened() && !frames_skill_hit_.isEmpty()) {
        hit_frames = &frames_skill_hit_;
    } else if (!frames_hit_.isEmpty()) {
        hit_frames = &frames_hit_;
    }

    if (!hit_frames || hit_frames->isEmpty()) {
        return;
    }

    // 如果只有一帧，在整个硬直时间内都显示这一帧
    if (hit_frames->size() == 1) {
        if (hit_anim_index_ == 0 && sprite_item_) {
            applySpriteTransform(sprite_item_, hit_frames->at(0), facing_right_, collision_rect_);
            hit_anim_index_ = 1; // 避免重复设置
        }
    }
    // 多帧动画
    else {
        // 更新动画帧
        if (hit_frame_duration_ > 0.0 && hit_anim_timer_ >= hit_frame_duration_) {
            hit_anim_timer_ = 0.0;
            hit_anim_index_ = (hit_anim_index_ + 1) % hit_frames->size();

            // 应用当前受击动画帧
            if (sprite_item_) {
                applySpriteTransform(sprite_item_, hit_frames->at(hit_anim_index_), facing_right_, collision_rect_);
            }
        }
    }
}

void player_entity::update_animation(qreal delta_time) {
    if (!sprite_item_) return;

    // 变换函数
    auto applyPixmap = [&](const QPixmap& px) {
        applySpriteTransform(sprite_item_, px, facing_right_, collision_rect_);
    };

    // 优先处理技能使用动画
    if (is_skill_use_anim_playing_) {
        update_skill_use_animation(delta_time);
        return;
    }

    // 受击状态
    if (is_hit_anim_playing_ && is_in_hit_stun()) {
        update_hit_animation(delta_time);
        return;
    }

    // === 修复：蓄力状态检查（放在攻击状态之前）===
    if (is_charging_) {
        // 向日葵女皇强化状态下的蓄力使用技能攻击动画
        if (get_character_id() == 1 && is_strengthened()) {
            // 安全检查：确保动画资源存在
            if (!frames_skill_attack_.isEmpty()) {
                // 使用独立的蓄力动画计时器，避免与其他状态冲突
                static qreal charge_anim_timer = 0.0;
                static int charge_anim_index = 0;

                charge_anim_timer += delta_time;
                Character::Stats stats = character_.getStats();

                // 计算动画帧索引
                if (charge_anim_timer >= stats.animInterval) {
                    charge_anim_timer = 0.0;
                    charge_anim_index = (charge_anim_index + 1) % frames_skill_attack_.size();
                }

                // 安全检查：确保索引在有效范围内
                if (charge_anim_index >= 0 && charge_anim_index < frames_skill_attack_.size()) {
                    applyPixmap(frames_skill_attack_.at(charge_anim_index));
                } else {
                    // 索引异常，重置到第一帧
                    charge_anim_index = 0;
                    if (!frames_skill_attack_.isEmpty()) {
                        applyPixmap(frames_skill_attack_.first());
                    }
                }
            } else {
                // 如果没有技能攻击动画，使用普通攻击动画作为回退
                if (!frames_attack_.isEmpty() && !frames_attack_.first().isNull()) {
                    applyPixmap(frames_attack_.first());
                }
            }
            return; // 蓄力状态下优先显示蓄力动画
        }
    }

    AnimState state = AnimState::None;
    const QVector<QPixmap>* seq = nullptr;

    // 攻击状态（远程和近战统一处理）
    if (is_attacking_) {
        // 向日葵女皇强化状态下使用技能攻击动画，其他情况使用普通攻击动画
        if (get_character_id() == 1 && is_strengthened() && !frames_skill_attack_.isEmpty()) {
            // 使用强化攻击动画
            if (body_attack_anim_index_ < frames_skill_attack_.size()) {
                applyPixmap(frames_skill_attack_.at(body_attack_anim_index_));
            }
        }
        // 其他角色的强化攻击动画
        else if (is_strengthened() && !frames_skill_attack_.isEmpty()) {
            if (body_attack_anim_index_ < frames_skill_attack_.size()) {
                applyPixmap(frames_skill_attack_.at(body_attack_anim_index_));
            }
        }
        // 普通攻击动画
        else if (!frames_attack_.isEmpty()) {
            if (body_attack_anim_index_ < frames_attack_.size()) {
                applyPixmap(frames_attack_.at(body_attack_anim_index_));
            }
        }
        return; // 攻击状态下优先显示攻击动画
    }

    // 防御
    if (is_defending_ && !frame_defend_.isNull()) {
        if (is_strengthened() && !frame_skill_defend_.isNull()) {state = AnimState::Skill_defend;}
        else {state = AnimState::Defend;}
    }
    // 空中
    else if (!is_on_ground && air_time_ > GameConstants::SHARED_AIR_ALLOWANCE) {
        const qreal eps1 = 500.0;
        const qreal eps2 = 750.0;
        const qreal eps3 = 200.0;
        if (velocity_y < -eps1 && !frame_air1_.isNull()) {
            if (is_strengthened() && !frame_skill_air1_.isNull()) {state = AnimState::Skill_air1;}
            else {state = AnimState::Air1;}
        } else if (velocity_y > eps2 && !frame_air5_.isNull()) {
            if (is_strengthened() && !frame_skill_air5_.isNull()) {state = AnimState::Skill_air5;}
            else {state = AnimState::Air5;}
        } else if (velocity_y < -eps3 && !frame_air2_.isNull()) {
            if (is_strengthened() && !frame_skill_air2_.isNull()) {state = AnimState::Skill_air2;}
            else {state = AnimState::Air2;}
        } else if (velocity_y > eps3 && !frame_air4_.isNull()) {
            if (is_strengthened() && !frame_skill_air4_.isNull()) {state = AnimState::Skill_air4;}
            else {state = AnimState::Air4;}
        } else if (!frame_air3_.isNull()) {
            if (is_strengthened() && !frame_skill_air3_.isNull()) {state = AnimState::Skill_air3;}
            else {state = AnimState::Air3;}
        }
    }
    // 地面
    else {
        if (qAbs(velocity_x) > 0.0 && !frames_run_.isEmpty()) {
            if (is_strengthened() && !frames_skill_run_.isEmpty()) {
                state = AnimState::Skill_run;
                seq = &frames_skill_run_;
            }
            else {
                state = AnimState::Run;
                seq = &frames_run_;
            }
        } else if (!frames_idle_fx_.isEmpty()) {
            if (is_strengthened() && !frames_skill_idle_.isEmpty()) {
                state = AnimState::Skill_idle;
                seq = &frames_skill_idle_;
            }
            else {
                state = AnimState::Idle;
                seq = &frames_idle_fx_;
            }
        }
    }

    // 状态切换
    if (state != last_anim_state_) {
        anim_index_ = 0;
        anim_timer_ = 0.0;
        last_anim_state_ = state;
    }

    // 防御状态
    if (state == AnimState::Defend) {
        applySpriteTransform(sprite_item_, frame_defend_, facing_right_, collision_rect_);
        return;
    }
    if (state == AnimState::Skill_defend) {
        applySpriteTransform(sprite_item_ , frame_skill_defend_, facing_right_, collision_rect_);
    }

    // 空中状态
    if (state == AnimState::Air1) {
        applyPixmap(frame_air1_);
        return;
    }
    if (state == AnimState::Skill_air1) {
        applyPixmap(frame_skill_air1_);
    }
    if (state == AnimState::Air2) {
        applyPixmap(frame_air2_);
        return;
    }
    if (state == AnimState::Skill_air2) {
        applyPixmap(frame_skill_air2_);
        return;
    }
    if (state == AnimState::Air3)  {
        applyPixmap(frame_air3_);
        return;
    }
    if (state == AnimState::Skill_air3) {
        applyPixmap(frame_skill_air3_);
        return;
    }
    if (state == AnimState::Air4) {
        applyPixmap(frame_air4_);
        return;
    }
    if (state == AnimState::Skill_air4) {
        applyPixmap(frame_skill_air4_);
        return;
    }
    if (state == AnimState::Air5) {
        applyPixmap(frame_air5_);
        return;
    }
    if (state == AnimState::Skill_air5) {
        applyPixmap(frame_skill_air5_);
        return;
    }

    // 序列帧动画（待机、奔跑、攻击）
    if (!seq || seq->isEmpty()) return;

    anim_timer_ += delta_time;
    Character::Stats stats = character_.getStats();
    if (anim_timer_ >= stats.animInterval) {
        anim_timer_ = 0.0;
        anim_index_ = (anim_index_ + 1) % seq->size();
    }

    applyPixmap(seq->at(anim_index_));
}

QPointF player_entity::attack_fx_local_pos() const {
    Character::Stats stats = character_.getStats();

    // 基于碰撞框中心计算攻击位置
    qreal attack_x_local = facing_right_
    ? collision_rect_.width()
    : -stats.attackWidth;

    qreal attack_y_local = collision_rect_.y() +
                          (collision_rect_.height() - stats.attackHeight) / 2.0;

    return QPointF(attack_x_local, attack_y_local);
}

// ==================== 输入处理 ====================
void player_entity::set_attack_key(bool pressed) {
    // 技能动画播放检查
    if (is_skill_use_anim_playing_) {
        return;
    }

    // 向日葵女皇强化状态下的蓄力逻辑
    if (get_character_id() == 1 && is_strengthened()) {
        if (pressed) {
            // 按下攻击键开始蓄力
            if (!is_charging_ && attack_cooldown_timer_ <= 0.0) {
                start_charging();
            }
        } else {
            // 松开攻击键释放蓄力攻击
            if (is_charging_) {
                release_charged_attack();
            }
        }
    } else {
        // 其他角色的原有逻辑
        if (pressed) {
            attack();
        }
    }
}

void player_entity::set_dash_key(bool pressed) {
    if (pressed) {
        dash();
    }
}

void player_entity::set_skill_key(bool pressed) {
    if (pressed) {
        use_skill();
    }
}

// ==================== 状态管理 ====================
void player_entity::set_mountain_effect(bool effected) {
    mountain_effected_ = effected;

    if (effected) {
        // 被大山压制时的效果
    } else {
        // 恢复效果
    }
}

void player_entity::set_mountain_debuff(bool slow, bool no_jump, bool no_dash, qreal duration) {
    mountain_debuff_slow_ = slow;
    mountain_debuff_no_jump_ = no_jump;
    mountain_debuff_no_dash_ = no_dash;
    mountain_debuff_timer_ = duration;

    // 保存原始速度（只在第一次应用debuff时保存）
    if (slow && original_max_speed_ == 0.0) {
        original_max_speed_ = character_.getStats().maxSpeed;
    }
}

void player_entity::update_mountain_debuff(qreal delta_time) {
    if (has_mountain_debuff()) {
        mountain_debuff_timer_ -= delta_time;

        if (mountain_debuff_timer_ <= 0.0) {
            // debuff时间结束，恢复状态
            mountain_debuff_slow_ = false;
            mountain_debuff_no_jump_ = false;
            mountain_debuff_no_dash_ = false;
            mountain_debuff_timer_ = 0.0;
        }
    }
}

void player_entity::disable_attack(qreal duration) {
    is_attack_disabled_ = true;
    attack_disable_timer_ = duration;
}

void player_entity::disable_energy_recovery(qreal duration) {
    is_energy_recovery_disabled_ = true;
    energy_recovery_disable_timer_ = duration;
}

void player_entity::restore_all_abilities() {
    is_attack_disabled_ = false;
    is_energy_recovery_disabled_ = false;
    attack_disable_timer_ = 0.0;
    energy_recovery_disable_timer_ = 0.0;
}

// ==================== 私有辅助函数 ====================
void player_entity::update_defend_color() {
    if (is_defending_ && !color_changed_) {
        // 进入防御状态，显示防御图片
        if (sprite_item_ && !frame_defend_.isNull()) {
            applySpriteTransform(sprite_item_, frame_defend_, facing_right_, collision_rect_);
        }
        color_changed_ = true;
    } else if (!is_defending_ && color_changed_) {
        // 退出防御状态，恢复正常动画
        color_changed_ = false;
        // 强制更新动画状态，让动画系统重新选择正确的状态
        last_anim_state_ = AnimState::None;
        anim_index_ = 0;
        anim_timer_ = 0.0;
    }
}

void player_entity::cleanupBullets() {
    // 子弹清理逻辑
}