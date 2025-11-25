//
// Created by 30484 on 25-11-18.
//

#include "skill_system.h"
#include "../common/debug_shape.h"
#include <QTimer>

SkillManager::SkillManager(QObject *parent): QObject(parent) {
    // 初始化恢复计时器
    restore_timer_ = new QTimer(this);
    restore_timer_->setSingleShot(true);
    connect(restore_timer_, &QTimer::timeout, this, &SkillManager::restoreOpponentState);
}

QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    if (!User || !User->is_using_skill()) return QPainterPath();

    int id = User->get_character_id();
    Character::Stats stats = User->get_stats();
    QRectF collision_rect = User->get_collision_rect();

    QPainterPath path;

    QPainterPath hitbox = QPainterPath();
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
            //TODO 其他角色的技能范围
            break;
        case 2:
            //TODO
            break;
        case 3:
            // TODO
            break;
        case 4:
           hitbox.addRect(User->mapToScene(User->get_collision_rect()).boundingRect());
            break;
        default:
            break;
    }

    return path;
    return hitbox;
}

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    if (!User || !target) return;

    int id = User->get_character_id();

    Character::Stats stats = User->get_stats();
    qreal dash_velocity = 3*stats.dashDistance / stats.skillDuration;
    switch (id) {
        case 0: { // 藏狐嘤嘤的技能 - "青春领域"
            // 获取角色属性中的技能持续时间
            Character::Stats stats = User->get_stats();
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
            //TODO 其他角色的技能效果
            break;
        case 2:
            //TODO
            break;
        case 3:
            // TODO
            break;
        case 4:
            User->set_v_x(User->is_facing_right() ? dash_velocity : -dash_velocity);
            // 重置垂直速度，确保冲刺是水平的
            User->set_v_y(0.0);
            // 冲刺期间重置其他可能影响速度的物理量
            User->set_acc_x(0.0);
            //设置无敌状态
            User->set_invincible(true);
            if (User->can_deal_damage_this_skill()) {
                QPainterPath me = drawSkillHitbox(User) , other;
                other.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());
                if (me.intersects(other)) {
                    target->take_damage(User->get_attack_damage());
                    User->mark_damage_dealt_this_skill();
                }
            }
            break;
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
            return false;
        case 2:
            return false;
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
        skill_effect_applied_.insert(User);  // 标记已应用
    } else {
        QPainterPath skill_hitbox = drawSkillHitbox(User);
        QPainterPath target_collision_rect;
        target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());

        if (skill_hitbox.intersects(target_collision_rect)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);  // 标记已应用
        }
        if (successfulRelease(User, target)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);  // 标记已应用
        }
    }
}

void SkillManager::resetSkillEffect(player_entity *User) {
    if (User) {
        skill_effect_applied_.remove(User);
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
}