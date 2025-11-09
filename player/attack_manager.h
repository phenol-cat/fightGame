#ifndef ATTACK_H
#define ATTACK_H
#include <QGraphicsScene>
#include <QObject>
#include <QPainterPath>
#include <QRectF>
#include "character.h"
#include "player.h"

//攻击管理类，负责管理攻击的实际实现和攻击范围划定
enum class ShapeType {
    Circle,
    Rectangle
};

// 返回圆形或矩形的 QPainterPath（宽高）
QPainterPath createShape(ShapeType type, const QPointF &center, qreal width, qreal height);

class attack_manager : public QObject{
public:
    explicit attack_manager(QObject *parent = nullptr);

    //返回攻击者的攻击范围
    QPainterPath getAttackRange(player* attacker);

};

#endif  // ATTACK_H
