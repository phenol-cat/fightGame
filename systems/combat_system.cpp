#include "combat_system.h"
#include "../entities/player_entity.h"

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

combat_system::combat_system(QObject * parent): QObject(parent){}

QPainterPath combat_system::getAttackRange(player_entity* attacker) {
    if (!attacker->is_attacking()) return QPainterPath();

    int id = attacker->get_character_id();
    Character::Stats stats = attacker->get_stats();
    QRectF collision_rect = attacker->get_collision_rect();

    // 统一计算攻击位置
    qreal attack_x;
    if (attacker->is_facing_right()) {
        attack_x = attacker->x() + collision_rect.x() + collision_rect.width();
    } else {
        attack_x = attacker->x() + collision_rect.x() - stats.attackWidth;
    }

    qreal attack_y = attacker->y() +
        collision_rect.y() + collision_rect.height() / 2 - stats.attackHeight / 2;

    QPointF attack_center(attack_x + stats.attackWidth / 2,
                         attack_y + stats.attackHeight / 2);

    QPainterPath path;

    // 统一使用矩形攻击范围，保持一致性
    // 如果确实需要不同形状，确保计算方式统一
    switch (id) {
        case 0: // 战士 - 矩形
        case 2: // 坦克 - 矩形
            path = createShape(ShapeType::Rectangle, attack_center,
                             stats.attackWidth, stats.attackHeight);
            break;
        case 1: // 刺客 - 圆形（但确保位置计算一致）
            // 使用攻击宽度作为半径，保持与矩形相同的中心点计算
            path = createShape(ShapeType::Circle, attack_center,
                             stats.attackWidth, stats.attackWidth); // 圆形宽高相等
            break;
        default:
            // 默认使用矩形
            path = createShape(ShapeType::Rectangle, attack_center,
                             stats.attackWidth, stats.attackHeight);
            break;
    }

    return path;
}