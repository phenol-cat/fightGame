//
// Created by 阿斯巴田 on 2025/10/20.
//
#include "platform.h"
#include <QBrush>
#include <QPen>

Platform::Platform(qreal x, qreal y, qreal width, qreal height, TerrainType type, QGraphicsItem* parent)
    : QGraphicsRectItem(0, 0, width, height, parent), type(type)
{
    setPos(x, y);
    // 调试用：根据类型设置颜色
    QColor color;
    switch(type) {
    case TerrainType::Ground:
        color = Qt::darkGreen;
        break;
    case TerrainType::Wall:
        color = Qt::gray;
        break;
    case TerrainType::OneWayPlatform:
        color = Qt::darkYellow;
        break;
    default:
        color = Qt::white;
    }
    setBrush(QBrush(color));
    setPen(QPen(Qt::black));
}