//
// Created by 30484 on 25-11-18.
//

#include "skill_system.h"
#include "../common/debug_shape.h"

SkillManager::SkillManager(QObject *parent): QObject(parent) {

}


QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    int id = User->get_character_id();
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
            // TODO
            break;
        default:
            break;
    }
    return QPainterPath();
}

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    int id = User->get_character_id();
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
            // TODO
            break;
        default:
            break;
    }
}

void SkillManager::checkCollision(player_entity *User, player_entity *target) {
    if (!User || !target || !User->is_using_skill() || target->is_dead()) return;

    QPainterPath skill_hitbox = SkillManager::drawSkillHitbox(User);
    QPainterPath target_collision_rect;
    target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());
    if (skill_hitbox.intersects(target_collision_rect)) {
        skillEffect(User, target);
    }
}


