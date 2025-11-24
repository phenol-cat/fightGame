//
// Created by 30484 on 25-11-18.
//

#include "skill_system.h"
#include "../common/debug_shape.h"

SkillManager::SkillManager(QObject *parent): QObject(parent) {

}


QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    int id = User->get_character_id();
    QPainterPath hitbox = QPainterPath();
    switch (id) {
        case 0:
            //TODO
            break;
        case 1:
            //TODO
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
    return hitbox;
}

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    int id = User->get_character_id();
    Character::Stats stats = User->get_stats();
    qreal dash_velocity = 3*stats.dashDistance / stats.skillDuration;
    switch (id) {
        case 0:
            //TODO
            break;
        case 1:
            //TODO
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

    if (successfulRelease(User, target)) {
        skillEffect(User, target);
    }
}


