#ifndef BULLET_ENTITY_H
#define BULLET_ENTITY_H

#include <QGraphicsPixmapItem>
#include <QTimer>
#include <QObject>
#include "character_definition.h"
#include "player_entity.h"

class player_entity;

class BulletEntity : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT

public:
    BulletEntity(player_entity* owner, const QPointF& startPos,
                 const QPointF& direction,
                 const QVector<QPixmap>& animationFrames = QVector<QPixmap>(),
                 QGraphicsItem* parent = nullptr);
    ~BulletEntity();

    // 基本信息
    player_entity* getOwner() const { return owner_; }
    int getDamage() const { return damage_; }
    qreal getSpeed() const { return speed_; }
    qreal getRange() const { return max_range_; }

    // 子弹控制
    void launch();
    void explode();
    void destroy();

    // 碰撞检测
    QRectF getHitbox() const;

    // 设置动画帧
    void setAnimationFrames(const QVector<QPixmap>& frames);
    void setAnimationInterval(qreal interval);

    // 子弹相关
    void setBulletSize(const QSize& size);
    void setChargingState(bool charging) { is_charging_ = charging; }
    bool isCharging() const { return is_charging_; }
    void setDamageInterval(qreal interval) { damage_interval_ = interval; }
    void setDirection(const QPointF& direction) { direction_ = direction; }
    void setDamage(int damage) { damage_ = damage; }
    QSize getBulletSize() const { return bullet_size_; }
    void updateTransformOrigin();

signals:
    void bulletHit(player_entity* target, int damage);
    void bulletExpired(BulletEntity* bullet);
    void bulletExploded(const QPointF& position);

private slots:
    void updatePosition();
    void updateAnimation();

private:
    void initBullet();
    void updateVisual();
    bool checkCollision();
    void handleCollision(player_entity* target);
    void applyHoming();

    player_entity* owner_;
    QPointF direction_;
    QPointF velocity_;
    qreal speed_;
    qreal max_range_;
    qreal traveled_distance_;
    int damage_;
    bool is_active_;

    // 特殊效果属性
    qreal explosion_radius_;     // 爆炸半径
    int pierce_count_;           // 穿透次数
    QVector<player_entity*> hit_targets_; // 已命中的目标

    QTimer* update_timer_;

    // 动画相关
    QVector<QPixmap> animation_frames_;
    int current_frame_index_;
    QTimer* animation_timer_;
    qreal animation_interval_;

    // 子弹尺寸
    QSize bullet_size_;

    // 蓄力相关
    bool is_charging_ = false;
    qreal damage_interval_ = 0.0;
    qreal damage_timer_ = 0.0;
    QMap<player_entity*, qreal> last_damage_time_; // 记录每个目标上次受到伤害的时间
};

#endif