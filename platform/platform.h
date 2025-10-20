//
// Created by 阿斯巴田 on 2025/10/20.
//

#ifndef FIGHT_GAME_PLATFORM_H
#define FIGHT_GAME_PLATFORM_H
#include <QGraphicsRectItem>

class Platform : public QGraphicsRectItem
{
public:
    // 定义地形类型
    enum class TerrainType {

        Ground,     // 实体地面 (玩家站立和重置跳跃次数)
        Wall,       // 实体墙壁 (阻挡水平移动)
        OneWayPlatform, // 单向平台 (可以从下向上穿过)
        DeathZone   // 死亡区域
    };

    Platform(qreal x, qreal y, qreal width, qreal height, TerrainType type, QGraphicsItem* parent = nullptr);

    TerrainType getType() const { return type; }

private:
    TerrainType type;
};

#endif //FIGHT_GAME_PLATFORM_H