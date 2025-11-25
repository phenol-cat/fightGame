//
// Created by 30484 on 25-11-18.
//

#include "skill_system.h"
#include "../common/debug_shape.h"
#include <QTimer>
#include <QGraphicsScene>
#include <QDebug>

// ShadowClone 实现
ShadowClone::ShadowClone(player_entity* owner, const QPointF& offset, QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent), owner_(owner), offset_(offset), is_active_(true), damage_timer_(0.0) {

    setOpacity(0.7);
    setZValue(owner_->zValue() - 1); // 在主体后面

    // 初始位置设置
    updatePosition();
    updateAnimation();
}

void ShadowClone::updatePosition() {
    if (!owner_ || !is_active_) return;

    // 计算分身位置：主体位置 + 偏移量
    QPointF owner_pos = owner_->pos();
    QPointF adjusted_offset = offset_;

    // 如果主体面向左，则偏移量的x分量需要取反
    if (!owner_->is_facing_right()) {
        adjusted_offset.setX(-offset_.x());
    }

    QPointF new_pos = owner_pos + adjusted_offset;
    setPos(new_pos);
}

void ShadowClone::updateAnimation() {
    if (!is_active_ || !owner_) return;

    QPixmap frame = owner_->getCurrentSpriteFrame();
    if (frame.isNull()) return;

    setPixmap(frame);

    // 完全复制人物本体的翻转逻辑
    const int w = frame.width(), h = frame.height();

    // 统一使用中心对齐 + 中心镜像（与本体完全一致）
    setOffset(-w/2.0, -h/2.0);
    setTransformOriginPoint(0.0, 0.0);
    setTransform(QTransform().scale(owner_->is_facing_right() ? 1.0 : -1.0, 1.0));

    // 对齐到碰撞框中心（与本体完全一致）
    QRectF collision_rect = owner_->get_collision_rect();
    const QPointF center = collision_rect.center();
    setPos(owner_->pos() + center);

    // 然后再加上偏移量
    QPointF adjusted_offset = offset_;
    if (!owner_->is_facing_right()) {
        adjusted_offset.setX(-offset_.x());
    }
    setPos(pos() + adjusted_offset);
}

QRectF ShadowClone::getDamageArea() const {
    if (!is_active_) return QRectF();

    // 分身的伤害范围 - 比分身稍大一些的圆形区域
    qreal radius = 80.0;
    QRectF bounds = boundingRect();
    QPointF center = pos() + bounds.center();
    return QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2);
}

void ShadowClone::checkDamage(player_entity* target, int damage) {
    if (!is_active_ || !target || target->is_dead()) return;

    damage_timer_ += GameConstants::FRAME_RATE_MS / 1000.0;

    if (damage_timer_ >= DAMAGE_INTERVAL) {
        // 检查目标是否在伤害范围内
        QRectF damage_area = getDamageArea();
        QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

        if (damage_area.intersects(target_rect)) {
            target->take_damage(damage);
        }

        damage_timer_ = 0.0;
    }
}

// SkillManager 实现
SkillManager::SkillManager(QObject *parent): QObject(parent) {
    // 初始化恢复计时器
    restore_timer_ = new QTimer(this);
    restore_timer_->setSingleShot(true);
    connect(restore_timer_, &QTimer::timeout, this, &SkillManager::restoreOpponentState);

    // 初始化状态映射
    steel_body_charge_states_.clear();
}

QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    if (!User || !User->is_using_skill()) return QPainterPath();

    int id = User->get_character_id();

    QPainterPath path;

    switch (id) {
        case 0: { // 藏狐嘤嘤 - 全屏范围
            // 使用游戏常量获取场景尺寸
            qreal scene_width = GameConstants::SCENE_WIDTH;
            qreal scene_height = GameConstants::SCENE_HEIGHT;

            // 创建覆盖全屏的矩形
            QRectF fullScreenRect(0, 0, scene_width, scene_height);
            path.addRect(fullScreenRect);
            break;
        }
        case 1:
            //向日葵女皇的技能范围
            break;
        case 2: {
            // 高雅人士 - 分身技能范围
            // 高雅人士的技能是生成分身，所以返回分身的伤害范围
            if (player_skill_states_.contains(User) && player_skill_states_[User].shadow_clones_active) {
                for (ShadowClone* clone : player_skill_states_[User].shadow_clones) {
                    if (clone && clone->isActive() && clone->getOwner() == User) {
                        QRectF damage_area = clone->getDamageArea();
                        path.addEllipse(damage_area);
                    }
                }
            }
        }
            break;
        case 3:
            // TODO
            break;
        case 4:
            path.addRect(User->mapToScene(User->get_collision_rect()).boundingRect());
            break;
        default:
            break;
    }

    return path;
}

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    if (!User || !target) return;

    int id = User->get_character_id();

    Character::Stats stats = User->get_stats();
    qreal dash_velocity = 3*stats.dashDistance / stats.skillDuration;
    switch (id) {
        case 0: { // 藏狐嘤嘤的技能 - "青春领域"
            // 获取角色属性中的技能持续时间
            qreal skill_duration = stats.skillDuration;

            // 更换背景图片
            emit changeBackground(1);

            // 悬空平台变色
            QColor foxColor(0, 200, 50);
            emit changePlatformColor(User->get_character_id(), foxColor);

            // 禁用对手的攻击和精力恢复
            if (target) {
                // 技能持续时间
                target->disable_attack(skill_duration);
                target->disable_energy_recovery(skill_duration);

                // 发射技能特效信号
                emit showSkillEffect(User->get_character_id(), 0);

                // 启动恢复计时器
                if (restore_timer_->isActive()) {
                    restore_timer_->stop();
                }
                restore_timer_->start(skill_duration * 1000);

                // 保存被禁用的对手
                disabled_opponent_ = target;
            }
            break;
        }
        case 1:
            //向日葵女皇的技能  - "女皇加冕"
            if (User->is_strengthened()) return;
            User->strengthen();
            break;
        case 2: { // 高雅人士 - 幻影分身 + 控制倒置
            // 检查该玩家是否已经有活跃的分身
            if (!player_skill_states_.contains(User) ||
                !player_skill_states_[User].shadow_clones_active) {

                createShadowClones(User);
                player_skill_states_[User].shadow_clones_active = true;
                player_skill_states_[User].shadow_clone_timer = shadow_clone_duration_;

                // 应用控制倒置效果
                if (target) {
                    applyControlInversion(target);
                }

                // 发射技能特效信号
                emit showSkillEffect(User->get_character_id(), 2);
            }
            break;
        }
        case 3:
            // TODO
            break;
        case 4: {
            User->set_v_x(User->is_facing_right() ? dash_velocity : -dash_velocity);
            User->set_v_y(0.0);
            User->set_acc_x(0.0);
            User->set_invincible(true);

            // 初始化钢铁之躯冲撞状态
            SteelBodyChargeState& charge_state = steel_body_charge_states_[User];
            charge_state.active = true;
            charge_state.damage_timer = 0.0;

            qDebug() << "钢铁之躯冲撞技能激活，开始持续伤害检测";
            break;
        }
        default:
            break;
    }
}

bool SkillManager::successfulRelease(player_entity *User, player_entity *target) {
    int id = User->get_character_id();
    switch (id) {
        case 0:
            return true;
        case 1:
            return true;
        case 2:
            return true; // 高雅人士技能直接成功
        case 3:
            return false;
        case 4:
            return true;
        default:
            return true;
    }
}


void SkillManager::checkSkill(player_entity *User, player_entity *target) {
    if (!User || !target || !User->is_using_skill() || target->is_dead()) return;

    // 检查该玩家的技能效果是否已经应用过
    if (skill_effect_applied_.contains(User)) {
        return;  // 已经应用过，不再重复应用
    }

    // 对于全屏技能，直接应用效果，无需碰撞检测
    int skillId = User->get_character_id();

    if (skillId == 0) {
        skillEffect(User, target);
    } else if (skillId == 2) {
        // 高雅人士的技能直接生效
        skillEffect(User, target);
    } else {
        QPainterPath skill_hitbox = drawSkillHitbox(User);
        QPainterPath target_collision_rect;
        target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());

        if (skill_hitbox.intersects(target_collision_rect)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);  // 标记已应用
        }
    }

    // 对于钢铁之躯，我们需要持续检测伤害，所以不在这里标记为已应用
    if (skillId != 4) { // 钢铁之躯是持续伤害，不在这里标记
        if (successfulRelease(User, target)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);  // 标记已应用
        }
    } else {
        // 钢铁之躯直接应用效果，但不标记为已应用，因为需要持续检测
        skillEffect(User, target);
    }

    // 更新控制倒置状态
    updateControlInversion(GameConstants::FRAME_RATE_MS / 1000.0);

    // 更新分身（如果该玩家的分身活跃）
    if (player_skill_states_.contains(User) &&
        player_skill_states_[User].shadow_clones_active) {
        updateShadowClones(User);
    }
}

void SkillManager::resetSkillEffect(player_entity *User) {
    if (User) {
        skill_effect_applied_.remove(User);
        // 同时清理钢铁之躯的冲撞状态
        steel_body_charge_states_.remove(User);
    }
}

void SkillManager::restoreOpponentState() {
    // 恢复背景图片
    emit restoreBackground();

    // 恢复平台颜色
    emit restorePlatformColor();

    // 恢复被禁用的对手状态
    if (disabled_opponent_) {
        disabled_opponent_->restore_all_abilities();
        disabled_opponent_ = nullptr;
    }

    // 清理所有分身
    clearAllShadowClones();

    // 清理所有控制倒置状态
    control_inversion_states_.clear();
}

// 控制倒置相关函数实现
void SkillManager::applyControlInversion(player_entity* target) {
    if (!target) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = true;
    state.timer = shadow_clone_duration_; // 使用分身持续时间作为倒置持续时间
    state.target = target;

    qDebug() << "控制倒置效果应用于玩家" << target->get_character_id();
}

void SkillManager::removeControlInversion(player_entity* target) {
    if (!target || !control_inversion_states_.contains(target)) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = false;
    state.timer = 0.0;

    // 从映射中移除
    control_inversion_states_.remove(target);
}

void SkillManager::updateControlInversion(qreal delta_time) {
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.active && state.target) {
            state.timer -= delta_time;
            if (state.timer <= 0.0) {
                state.active = false;
                qDebug() << "控制倒置效果自然结束，玩家" << state.target->get_character_id();
                it = control_inversion_states_.erase(it);
                continue;
            }
        }
        ++it;
    }
}

bool SkillManager::isControlInverted(player_entity* target) const {
    return control_inversion_states_.contains(target) &&
           control_inversion_states_[target].active;
}

// 持续伤害更新方法
void SkillManager::updateContinuousEffects(qreal delta_time) {
    // 更新钢铁之躯冲撞伤害
    for (auto it = steel_body_charge_states_.begin(); it != steel_body_charge_states_.end();) {
        player_entity* user = it.key();
        SteelBodyChargeState& state = it.value();

        if (!user || !user->is_using_skill() || !state.active) {
            // 技能结束或用户无效，清理状态
            it = steel_body_charge_states_.erase(it);
            continue;
        }

        player_entity* target = getOpponent(user);
        if (target) {
            updateSteelBodyCharge(user, target, delta_time);
        }

        ++it;
    }

    // 更新控制倒置状态（如果之前没有调用的话）
    updateControlInversion(delta_time);
}

// 钢铁之躯冲撞伤害检测实现
void SkillManager::updateSteelBodyCharge(player_entity* user, player_entity* target, qreal delta_time) {
    if (!user || !target || target->is_dead() || target->is_invincible()) {
        return;
    }

    SteelBodyChargeState& state = steel_body_charge_states_[user];
    state.damage_timer += delta_time;

    // 检查伤害间隔
    if (state.damage_timer >= SteelBodyChargeState::DAMAGE_INTERVAL) {
        // 计算扩展的伤害范围（包含冲刺路径）
        QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();
        qreal extend_distance = 60.0; // 向前延伸的距离

        QRectF damage_rect;
        if (user->is_facing_right()) {
            damage_rect = QRectF(user_rect.x(), user_rect.y(),
                                user_rect.width() + extend_distance, user_rect.height());
        } else {
            damage_rect = QRectF(user_rect.x() - extend_distance, user_rect.y(),
                                user_rect.width() + extend_distance, user_rect.height());
        }

        QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

        if (damage_rect.intersects(target_rect)) {
            // 造成伤害（减半伤害避免太强）
            int damage = user->get_attack_damage() / 2;
            target->take_damage(damage);

            // 添加击退效果
            target->set_v_x(user->is_facing_right() ? 150.0 : -150.0);
            target->set_v_y(-80.0);

            qDebug() << "钢铁之躯冲撞造成伤害:" << damage;

            // 重置伤害计时器
            state.damage_timer = 0.0;
        }
    }
}

// 分身管理函数
void SkillManager::createShadowClones(player_entity* user) {
    if (!user) return;

    // 清理该玩家的旧分身
    clearShadowClones(user);

    // 初始化该玩家的技能状态（如果不存在）
    if (!player_skill_states_.contains(user)) {
        player_skill_states_[user] = PlayerSkillState();
    }

    // 计算分身位置偏移（相对于主体中心）
    qreal base_offset_x = user->get_width() * 0.5; // 基于碰撞框宽度

    QVector<QPointF> offsets = {
        QPointF(-base_offset_x, 55),
        QPointF(-base_offset_x, -55),
        QPointF(-base_offset_x * 2, 0),
        QPointF(base_offset_x, 55),
        QPointF(base_offset_x, -55),
        QPointF(base_offset_x * 2, 0),
        QPointF(0, 110),
        QPointF(0, -110)
    };

    // 获取用户所在的场景
    QGraphicsScene* scene = user->scene();
    if (!scene) return;

    for (const QPointF& offset : offsets) {
        ShadowClone* clone = new ShadowClone(user, offset);
        player_skill_states_[user].shadow_clones.append(clone);
        scene->addItem(clone);
    }
}

void SkillManager::updateShadowClones(player_entity* user) {
    if (!player_skill_states_.contains(user) ||
        !player_skill_states_[user].shadow_clones_active) {
        return;
        }

    PlayerSkillState& state = player_skill_states_[user];

    // 更新分身计时器
    state.shadow_clone_timer -= GameConstants::FRAME_RATE_MS / 1000.0;
    if (state.shadow_clone_timer <= 0.0) {
        // 技能结束，移除控制倒置效果
        player_entity* target = getOpponent(user);
        if (target) {
            removeControlInversion(target);
        }

        clearShadowClones(user);
        state.shadow_clones_active = false;
        return;
    }

    // 更新每个分身的位置和动画
    for (ShadowClone* clone : state.shadow_clones) {
        if (clone && clone->isActive()) {
            // 使用分身自己的拥有者来更新，而不是传入的user
            clone->updatePosition();
            clone->updateAnimation();

            // 检查并造成伤害 - 目标应该是技能使用者的对手
            player_entity* target = getOpponent(clone->getOwner());
            if (target) {
                clone->checkDamage(target, clone->getOwner()->get_attack_damage() / 10);
            }
        }
    }
}

void SkillManager::clearShadowClones(player_entity* user) {
    if (!player_skill_states_.contains(user)) return;

    PlayerSkillState& state = player_skill_states_[user];

    // 移除控制倒置效果
    player_entity* target = getOpponent(user);
    if (target) {
        removeControlInversion(target);
    }

    for (ShadowClone* clone : state.shadow_clones) {
        if (clone) {
            if (clone->scene()) {
                clone->scene()->removeItem(clone);
            }
            delete clone;
        }
    }
    state.shadow_clones.clear();
    state.shadow_clones_active = false;
    state.shadow_clone_timer = 0.0;
}

void SkillManager::clearAllShadowClones() {
    // 清理所有控制倒置状态
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.active && state.target) {state.active = false;}
        it = control_inversion_states_.erase(it);
    }

    // 清理所有钢铁之躯冲撞状态
    steel_body_charge_states_.clear();

    for (auto it = player_skill_states_.begin(); it != player_skill_states_.end(); ++it) {
        clearShadowClones(it.key());
    }
    player_skill_states_.clear();
}

// 辅助函数：获取对手
player_entity* SkillManager::getOpponent(player_entity* user) {
    if (!player_manager_ || !user) return nullptr;

    // 获取两个玩家
    player_entity* p1 = player_manager_->player1();
    player_entity* p2 = player_manager_->player2();

    // 返回不是user的那个玩家
    if (p1 && p1 != user) return p1;
    if (p2 && p2 != user) return p2;

    return nullptr;
}