//
// Created by 阿斯巴田 on 2025/10/20.
//

#ifndef FIGHT_GAME_PLATFORM_H
#define FIGHT_GAME_PLATFORM_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>

class Platform : public QGraphicsRectItem
{
public:
    // 定义地形类型
    enum class TerrainType {
        Ground,         // 实体地面，玩家可以站立和重置跳跃次数
        Wall,           // 实体墙壁，阻挡水平移动
        OneWayPlatform, // 单向平台，可以从下向上穿过
        DeathZone       // 死亡区域
    };

    Platform(qreal x, qreal y, qreal width, qreal height, TerrainType type, QGraphicsItem* parent = nullptr);

    // 获取地形类型
    TerrainType getType() const { return type; }

    // 设置平台颜色
    void setColor(const QColor& color) {setBrush(QBrush(color));}

private:
    TerrainType type;  // 平台的地形类型
};

#endif