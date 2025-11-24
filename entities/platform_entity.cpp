//
// Created by 阿斯巴田 on 2025/10/20.
//

#include "platform_entity.h"
#include <QBrush>
#include <QPen>

Platform::Platform(qreal x, qreal y, qreal width, qreal height, TerrainType type, QGraphicsItem* parent)
    : QGraphicsRectItem(0, 0, width, height, parent), type(type)
{
    setPos(x, y);

    // 根据地形类型设置不同的颜色
    QColor color;
    switch(type) {
        case TerrainType::Ground:
            color = Qt::green;
            break;
        case TerrainType::Wall:
            color = Qt::green;
            break;
        case TerrainType::OneWayPlatform:
            color = QColor(200, 100, 0, 255);
            break;
        default:
            color = Qt::white;
    }

    // 设置平台的填充色和边框
    setBrush(QBrush(color));
    setPen(QPen(Qt::black));
}