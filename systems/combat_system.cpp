#include "combat_system.h"
#include "../entities/player_entity.h"

// 几何工具函数实现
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

// 构造函数
combat_system::combat_system(QObject * parent): QObject(parent){}

// 攻击范围获取方法实现
QPainterPath combat_system::getAttackRange(player_entity* attacker) {
    if (!attacker->is_attacking()) return QPainterPath();

    int id = attacker->get_character_id();
    Character::Stats stats = attacker->get_stats();
    QRectF collision_rect = attacker->get_collision_rect();

    // 统一计算攻击位置
    qreal attack_x;
    if (attacker->is_facing_right()) {
        attack_x = attacker->x() + collision_rect.width();  // 从右侧边界开始
    } else {
        attack_x = attacker->x() - stats.attackWidth;       // 从左侧边界向左延伸
    }

    qreal attack_y = attacker->y() +
        collision_rect.y() + collision_rect.height() / 2 - stats.attackHeight / 2;

    QPointF attack_center(attack_x + stats.attackWidth / 2,
                         attack_y + stats.attackHeight / 2);

    QPainterPath path;

    // 统一使用矩形攻击范围，保持一致性
    switch (id) {
        case 0: // 藏狐嘤嘤
        case 1: // 向日葵女皇
        case 2: // 高雅人士
        case 3: // 择玉鹿
        case 4: // 钢铁之躯
            path = createShape(ShapeType::Rectangle, attack_center,
                             stats.attackWidth, stats.attackHeight);
            break;
        default:
            path = createShape(ShapeType::Rectangle, attack_center,
                             stats.attackWidth, stats.attackHeight);
            break;
    }

    return path;
}