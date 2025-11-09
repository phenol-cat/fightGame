#ifndef ATTACK_H
#define ATTACK_H

#include <QObject>
#include <QPainterPath>
#include <QRectF>
#include "../entities/player_entity.h"

//攻击管理类，负责管理攻击的实际实现和攻击范围划定
enum class ShapeType {
    Circle,
    Rectangle
};

// 返回圆形或矩形的 QPainterPath（宽高）
QPainterPath createShape(ShapeType type, const QPointF &center, qreal width, qreal height);

class combat_system : public QObject{
public:
    explicit combat_system(QObject *parent = nullptr);

    //返回攻击者的攻击范围
    QPainterPath getAttackRange(player_entity* attacker);

};

#endif  // ATTACK_H
