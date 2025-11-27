#ifndef ATTACK_H
#define ATTACK_H

#include <QObject>
#include <QPainterPath>
#include <QRectF>
#include "../entities/player_entity.h"

// 攻击形状类型枚举
enum class ShapeType {
    Circle,
    Rectangle
};

// 几何工具函数
QPainterPath createShape(ShapeType type, const QPointF &center, qreal width, qreal height);

// 战斗系统类
// 负责管理攻击的实际实现和攻击范围划定
class combat_system : public QObject{
public:
    explicit combat_system(QObject *parent = nullptr);

    // 攻击范围获取方法
    QPainterPath getAttackRange(player_entity* attacker);
};

#endif