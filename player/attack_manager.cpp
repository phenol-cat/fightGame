#include "attack_manager.h"
#include "player.h"

QPainterPath createShape(ShapeType type, const QPointF &center, qreal width , qreal height) {
    QPainterPath path;

    switch (type) {
        case ShapeType::Circle:
            // 创建圆形
                path.addEllipse(center, width, height);
        break;

        case ShapeType::Rectangle:
            // 创建正方形
                QRectF rect(center.x() - width/2, center.y() - height/2, width, height);
        path.addRect(rect);
        break;
    }

    return path;
}

attack_manager::attack_manager(QObject * parent): QObject(parent){}

QPainterPath attack_manager::getAttackRange(player* attacker) {
    if (!attacker->is_attacking()) return QPainterPath();
    int id = attacker->get_character_id();
    Character::Stats stats = attacker->get_stats();
    qreal attack_x;
    QRectF collision_rect = attacker->get_collision_rect();
    QPainterPath path;
    if (attacker->is_facing_right()) {
        attack_x = attacker->x() + collision_rect.x() + collision_rect.width();
    } else {
        attack_x = attacker->x() + collision_rect.x() - stats.attackWidth;
    }
    qreal attack_y = attacker->y() +
        collision_rect.y() + collision_rect.height() / 2 - stats.attackHeight / 2;
    switch (id) {
        case 0:
            path = createShape(ShapeType::Rectangle,
                QPoint(attack_x+stats.attackWidth/2,attack_y+stats.attackHeight/2),
                stats.attackWidth,stats.attackHeight);
            break;
        case 1:
            path = createShape(ShapeType::Circle,
                QPoint(attack_x+stats.attackWidth/2 , attack_y+stats.attackHeight/2),
                2*stats.attackWidth,2*stats.attackHeight);
            break;
        case 2:
            path = createShape(ShapeType::Rectangle,
                QPoint(attack_x+stats.attackWidth/2,attack_y+stats.attackHeight/2),
                stats.attackWidth,stats.attackHeight);
            break;
        default:
            break;
    }
    return path;
}

