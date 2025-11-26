#include "bullet_entity.h"
#include "player_entity.h"
#include "platform_entity.h"
#include <qdatetime.h>
#include <QGraphicsScene>
#include <QPainter>
#include <QDebug>

BulletEntity::BulletEntity(player_entity* owner, const QPointF& startPos,
                         const QPointF& direction,
                         const QVector<QPixmap>& animationFrames,
                         QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent),
      owner_(owner),
      direction_(direction),
      is_active_(false),
      animation_frames_(animationFrames),
      current_frame_index_(0),
      animation_timer_(nullptr),
      animation_interval_(50.0),
      bullet_size_(QSize(20, 10)) { // 默认尺寸

    // 设置初始位置
    setPos(startPos);

    // 根据子弹类型设置属性
    Character::Stats ownerStats = owner_->get_stats();

    damage_ = ownerStats.attackDamage;
    speed_ = 1000.0;
    max_range_ = 1000.0;
    pierce_count_ = 0;
    traveled_distance_ = 0.0;

    // 初始化子弹外观
    initBullet();

    // 创建更新定时器
    update_timer_ = new QTimer(this);
    connect(update_timer_, &QTimer::timeout, this, &BulletEntity::updatePosition);

    // 创建动画定时器
    animation_timer_ = new QTimer(this);
    connect(animation_timer_, &QTimer::timeout, this, &BulletEntity::updateAnimation);
}

BulletEntity::~BulletEntity() {
    if (update_timer_ && update_timer_->isActive()) {
        update_timer_->stop();
    }
    if (animation_timer_ && animation_timer_->isActive()) {
        animation_timer_->stop();
    }
}

void BulletEntity::setBulletSize(const QSize& size) {
    bullet_size_ = size;

    // 如果有动画帧，立即重新缩放所有帧
    if (!animation_frames_.isEmpty()) {
        QVector<QPixmap> scaled_frames;
        for (const QPixmap& frame : animation_frames_) {
            scaled_frames.append(frame.scaled(bullet_size_,
                                            Qt::IgnoreAspectRatio,
                                            Qt::SmoothTransformation));
        }
        animation_frames_ = scaled_frames;

        // 更新当前显示的帧
        if (current_frame_index_ < animation_frames_.size()) {
            setPixmap(animation_frames_.at(current_frame_index_));
            updateTransformOrigin();
        }
    } else {
        // 如果没有动画帧，重新初始化默认外观
        initBullet();
    }

    // 确保变换原点正确设置
    updateTransformOrigin();
}

void BulletEntity::initBullet() {
    // 创建默认子弹图片，使用设定的尺寸
    QPixmap bulletPixmap(bullet_size_);
    bulletPixmap.fill(Qt::transparent);

    QPainter painter(&bulletPixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    // 根据子弹类型设置不同颜色
    QColor bulletColor;
    bulletColor = Qt::yellow;

    painter.setBrush(QBrush(bulletColor));
    painter.setPen(QPen(Qt::black, 1));

    // 绘制与碰撞框完全匹配的图形
    painter.drawEllipse(0, 0, bullet_size_.width(), bullet_size_.height());

    setPixmap(bulletPixmap);
    updateTransformOrigin();

    // 根据方向旋转子弹
    qreal angle = qRadiansToDegrees(qAtan2(direction_.y(), direction_.x()));
    setRotation(angle);
}

void BulletEntity::updateTransformOrigin() {
    if (!pixmap().isNull()) {
        QPixmap currentPixmap = pixmap();
        setTransformOriginPoint(currentPixmap.width() / 2.0, currentPixmap.height() / 2.0);
    }
}

void BulletEntity::launch() {
    if (is_active_) return;

    is_active_ = true;

    // 蓄力状态下不设置速度
    if (!is_charging_) {
        velocity_ = direction_ * speed_;
    }

    // 开始更新
    update_timer_->start(16); // ~60 FPS

    // 开始动画
    if (!animation_frames_.isEmpty() && animation_timer_) {
        animation_timer_->start(animation_interval_);
    }
}

void BulletEntity::updatePosition() {
    if (!is_active_ || !scene()) return;

    // 蓄力状态下不移动
    if (is_charging_) {
        updateVisual();
        return;
    }

    // 计算移动距离
    qreal deltaTime = 0.016;
    QPointF movement = velocity_ * deltaTime;
    qreal moveDistance = movement.manhattanLength();

    // 更新位置
    setPos(pos() + movement);
    traveled_distance_ += moveDistance;

    // 更新视觉效果
    updateVisual();

    // 检查碰撞
    checkCollision();

    // 检查是否超出范围
    if (traveled_distance_ >= max_range_) {
        emit bulletExpired(this);
        if (scene()) {
            scene()->removeItem(this);
        }
        deleteLater();
        return;
    }

    // 检查是否超出场景边界
    if (!scene()->sceneRect().contains(pos())) {
        emit bulletExpired(this);
        if (scene()) {
            scene()->removeItem(this);
        }
        deleteLater();
        return;
    }
}

void BulletEntity::updateAnimation() {
    if (animation_frames_.isEmpty()) return;

    // 更新当前帧索引
    current_frame_index_ = (current_frame_index_ + 1) % animation_frames_.size();

    // 应用新帧（已经缩放过的）
    setPixmap(animation_frames_.at(current_frame_index_));
    updateTransformOrigin();
}

void BulletEntity::setAnimationFrames(const QVector<QPixmap>& frames) {
    animation_frames_.clear();

    // 缩放所有帧到子弹尺寸
    for (const QPixmap& frame : frames) {
        animation_frames_.append(frame.scaled(bullet_size_,
                                            Qt::IgnoreAspectRatio,
                                            Qt::SmoothTransformation));
    }

    current_frame_index_ = 0;

    if (!animation_frames_.isEmpty()) {
        setPixmap(animation_frames_.first());
        updateTransformOrigin();
    }
}

void BulletEntity::setAnimationInterval(qreal interval) {
    animation_interval_ = interval;
    if (animation_timer_ && animation_timer_->isActive()) {
        animation_timer_->stop();
        animation_timer_->start(animation_interval_);
    }
}

bool BulletEntity::checkCollision() {
    if (!scene() || is_charging_) return false; // 蓄力状态下不检测碰撞

    // 获取场景中的所有玩家
    QList<player_entity*> players;
    QList<QGraphicsItem*> allItems = scene()->items();

    for (QGraphicsItem* item : allItems) {
        player_entity* player = dynamic_cast<player_entity*>(item);
        if (player) {
            players.append(player);
        }
    }

    // 检测与每个玩家的碰撞
    for (player_entity* target : players) {
        if (target != owner_ && !target->is_dead()) {
            QRectF targetRect = target->mapToScene(target->get_collision_rect()).boundingRect();
            QRectF bulletRect = getHitbox();

            if (bulletRect.intersects(targetRect)) {
                // 检查伤害间隔
                qreal current_time = QDateTime::currentMSecsSinceEpoch() / 1000.0;
                qreal last_time = last_damage_time_.value(target, 0.0);

                if (current_time - last_time >= damage_interval_) {
                    handleCollision(target);
                    last_damage_time_[target] = current_time;
                }
                return true;
            }
        }
    }

    return false;
}


void BulletEntity::handleCollision(player_entity* target) {
    // 记录命中的目标
    hit_targets_.append(target);

    // 发射命中信号
    emit bulletHit(target, damage_);
}

void BulletEntity::explode() {
    if (!scene()) return;

    // 发射爆炸信号
    emit bulletExploded(pos());

    // 对爆炸范围内的所有敌人造成伤害
    QList<QGraphicsItem*> items = scene()->items(QRectF(
        pos().x() - explosion_radius_, pos().y() - explosion_radius_,
        explosion_radius_ * 2, explosion_radius_ * 2
    ));

    for (QGraphicsItem* item : items) {
        player_entity* target = dynamic_cast<player_entity*>(item);
        if (target && target != owner_ && !target->is_dead()) {
            qreal distance = QLineF(pos(), target->pos()).length();
            if (distance <= explosion_radius_) {
                // 距离越近伤害越高
                qreal damageMultiplier = 1.0 - (distance / explosion_radius_);
                int explosionDamage = static_cast<int>(damage_ * (1.0 + damageMultiplier));
                emit bulletHit(target, explosionDamage);
            }
        }
    }

    // 移除子弹
    emit bulletExpired(this);
    if (scene()) {
        scene()->removeItem(this);
    }
    deleteLater();
}

QRectF BulletEntity::getHitbox() const {
    QRectF hitbox(-bullet_size_.width() / 2, -bullet_size_.height() / 2,
                  bullet_size_.width(), bullet_size_.height());
    return hitbox.translated(pos());
}

void BulletEntity::updateVisual() {
    // 可以在这里添加子弹的视觉特效，比如尾迹等
}

void BulletEntity::destroy() {
    if (update_timer_ && update_timer_->isActive()) {
        update_timer_->stop();
    }
    
    if (scene()) {
        scene()->removeItem(this);
    }
    deleteLater();
}