//
// Created by 30484 on 25-11-18.
//

#include "skill_system.h"
#include "../common/debug_shape.h"
#include "../entities/platform_entity.h"
#include <QTimer>
#include <QGraphicsScene>
#include <QDebug>
#include <QRandomGenerator>

// ShadowClone 实现
ShadowClone::ShadowClone(player_entity* owner, const QPointF& offset, QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent), owner_(owner), offset_(offset), is_active_(true), damage_timer_(0.0) {

    // 初始化分身朝向与本体一致
    clone_facing_right_ = owner_->is_facing_right();

    setOpacity(0.7);
    setZValue(owner_->zValue() - 1); // 在主体后面

    // 创建攻击特效项 - 改为场景的直接子项
    attack_fx_item_ = new QGraphicsPixmapItem();
    attack_fx_item_->setZValue(1000); // 与本体相同的层级，确保在最上面
    attack_fx_item_->setVisible(false);

    // 设置攻击特效的变换原点为中心点
    attack_fx_item_->setTransformOriginPoint(attack_fx_size_.width() / 2, attack_fx_size_.height() / 2);

    // 初始位置设置
    updatePosition();
    updateAnimation();
}

ShadowClone::~ShadowClone() {
    // 清理攻击特效
    if (attack_fx_item_) {
        if (attack_fx_item_->scene()) {
            attack_fx_item_->scene()->removeItem(attack_fx_item_);
        }
        delete attack_fx_item_;
        attack_fx_item_ = nullptr;
    }
}

void ShadowClone::updatePosition() {
    if (!owner_ || !is_active_) return;

    // 计算分身位置：主体位置 + 偏移量
    QPointF owner_pos = owner_->pos();
    QPointF adjusted_offset = offset_;

    // 如果主体面向左，则偏移量的x分量需要取反
    if (!owner_->is_facing_right()) {
        adjusted_offset.setX(-offset_.x());
    }

    QPointF new_pos = owner_pos + adjusted_offset;
    setPos(new_pos);

    // 更新攻击特效位置
    updateAttackFxPosition();
}

void ShadowClone::updateAnimation() {
    if (!is_active_ || !owner_) return;

    // 更新分身朝向与本体一致
    clone_facing_right_ = owner_->is_facing_right();

    QPixmap frame = owner_->getCurrentSpriteFrame();
    if (frame.isNull()) return;

    setPixmap(frame);

    // 完全复制人物本体的翻转逻辑
    const int w = frame.width(), h = frame.height();

    // 统一使用中心对齐 + 中心镜像（与本体完全一致）
    setOffset(-w/2.0, -h/2.0);
    setTransformOriginPoint(0.0, 0.0);

    // 使用分身的朝向进行翻转
    setTransform(QTransform().scale(clone_facing_right_ ? 1.0 : -1.0, 1.0));

    // 对齐到碰撞框中心（与本体完全一致）
    QRectF collision_rect = owner_->get_collision_rect();
    const QPointF center = collision_rect.center();
    setPos(owner_->pos() + center);

    // 然后再加上偏移量
    QPointF adjusted_offset = offset_;
    if (!clone_facing_right_) {
        adjusted_offset.setX(-offset_.x());
    }
    setPos(pos() + adjusted_offset);

    // 更新攻击特效位置（每次动画更新都要调用）
    updateAttackFxPosition();
}

QRectF ShadowClone::getDamageArea() const {
    if (!is_active_) return QRectF();

    // 分身的伤害范围 - 比分身稍大一些的圆形区域
    qreal radius = 80.0;
    QRectF bounds = boundingRect();
    QPointF center = pos() + bounds.center();
    return QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2);
}

void ShadowClone::checkDamage(player_entity* target, int damage) {
    if (!is_active_ || !target || target->is_dead()) return;

    damage_timer_ += GameConstants::FRAME_RATE_MS / 1000.0;

    if (damage_timer_ >= DAMAGE_INTERVAL) {
        // 检查目标是否在伤害范围内
        QRectF damage_area = getDamageArea();
        QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

        if (damage_area.intersects(target_rect)) {
            target->take_damage(damage);
        }

        damage_timer_ = 0.0;
    }
}

// 新增：分身攻击相关方法
void ShadowClone::startAttack() {
    if (!is_active_) return;

    is_attacking_ = true;
    attack_timer_ = attack_duration_;
    has_dealt_attack_damage_ = false;

    // 使用与本体相同的帧持续时间计算方式
    if (!attack_fx_frames_.isEmpty()) {
        attack_fx_frame_duration_ = attack_duration_ / attack_fx_frames_.size();
    } else {
        attack_fx_frame_duration_ = 0.05; // 回退值
    }

    // 显示攻击特效 - 确保添加到场景
    if (attack_fx_item_ && !attack_fx_frames_.isEmpty()) {
        // 如果特效不在场景中，添加到场景
        if (!attack_fx_item_->scene() && scene()) {
            scene()->addItem(attack_fx_item_);
        }

        attack_fx_item_->setVisible(true);
        attack_fx_index_ = 0;
        attack_fx_timer_ = 0.0;
        attack_fx_item_->setPixmap(attack_fx_frames_.first());
        updateAttackFxPosition();
    }
}

void ShadowClone::updateAttack(qreal delta_time) {
    if (!is_attacking_) {
        // 隐藏攻击特效但不从场景移除
        if (attack_fx_item_) {
            attack_fx_item_->setVisible(false);
        }
        return;
    }

    attack_timer_ -= delta_time;

    // 更新攻击特效动画
    if (attack_fx_item_ && attack_fx_item_->isVisible() && !attack_fx_frames_.isEmpty()) {
        attack_fx_timer_ += delta_time;

        // 使用本体的 while 循环机制确保帧率稳定
        while (attack_fx_timer_ >= attack_fx_frame_duration_ &&
               attack_fx_index_ < attack_fx_frames_.size() - 1) {
            attack_fx_timer_ -= attack_fx_frame_duration_;
            attack_fx_index_++;

            if (attack_fx_index_ < attack_fx_frames_.size()) {
                attack_fx_item_->setPixmap(attack_fx_frames_.at(attack_fx_index_));
                updateAttackFxPosition();
            }
               }
    }

    if (attack_timer_ <= 0.0) {
        is_attacking_ = false;
        has_dealt_attack_damage_ = false;

        // 攻击结束后隐藏特效
        if (attack_fx_item_) {
            attack_fx_item_->setVisible(false);
        }

        // 重置动画状态
        attack_fx_index_ = 0;
        attack_fx_timer_ = 0.0;
    }
}

QRectF ShadowClone::getAttackRange() const {
    if (!is_active_ || !is_attacking_) return QRectF();

    // 分身的攻击范围 - 基于分身位置和朝向
    QRectF bounds = boundingRect();
    QPointF center = pos() + bounds.center();

    qreal attack_width = 80.0;
    qreal attack_height = 80.0;

    // 根据分身朝向决定攻击方向
    qreal offset_x;
    if (clone_facing_right_) {
        offset_x = bounds.width() / 2;
    } else {
        offset_x = -bounds.width() / 2 - attack_width;
    }

    return QRectF(center.x() + offset_x,
                  center.y() - attack_height / 2,
                  attack_width, attack_height);
}

// 新增：攻击特效相关方法
void ShadowClone::loadAttackFxFrames(const QVector<QPixmap>& frames) {
    attack_fx_frames_ = frames;

    // 缩放特效帧到合适尺寸
    for (QPixmap& frame : attack_fx_frames_) {
        if (!frame.isNull()) {
            frame = frame.scaled(attack_fx_size_, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

    // 如果有特效帧，设置攻击特效的初始位置
    if (!attack_fx_frames_.isEmpty() && attack_fx_item_) {
        attack_fx_item_->setPixmap(attack_fx_frames_.first());
        updateAttackFxPosition();
    }
}

void ShadowClone::updateAttackFxPosition() {
    if (!attack_fx_item_ || !owner_) return;

    // 获取分身碰撞框
    QRectF collision_rect = owner_->get_collision_rect();
    qreal clone_width = collision_rect.width();
    qreal clone_height = collision_rect.height();

    // 计算攻击特效位置（局部坐标）
    qreal offset_x, offset_y;

    if (clone_facing_right_) {
        // 面向右时，攻击特效在右侧
        offset_x = clone_width / 2;
    } else {
        // 面向左时，攻击特效在左侧
        offset_x =  attack_fx_size_.width();
    }

    // 垂直居中
    offset_y = (clone_height - attack_fx_size_.height()) / 2 - clone_height / 2;

    // 转换为场景坐标
    QPointF local_pos(offset_x, offset_y);
    QPointF scene_pos = mapToScene(local_pos);

    // 设置攻击特效位置（场景坐标）
    attack_fx_item_->setPos(scene_pos);

    // 重置变换原点为中心
    attack_fx_item_->setTransformOriginPoint(attack_fx_size_.width() / 2, attack_fx_size_.height() / 2);

    // 根据分身朝向设置攻击特效的翻转
    attack_fx_item_->setTransform(QTransform().scale(clone_facing_right_ ? 1.0 : -1.0, 1.0));

    qDebug() << "分身攻击特效场景位置:" << scene_pos << "，朝向:" << (clone_facing_right_ ? "右" : "左");
}

// SkillManager 实现
SkillManager::SkillManager(QObject *parent): QObject(parent) {
    // 初始化各角色的恢复计时器
    for (int i = 0; i < 5; ++i) {
        QTimer* timer = new QTimer(this);
        timer->setSingleShot(true);
        restore_timers_[i] = timer;
    }

    // 连接各角色的计时器到对应的清理函数
    connect(restore_timers_[0], &QTimer::timeout, this, &SkillManager::restoreFoxState);
    connect(restore_timers_[1], &QTimer::timeout, this, &SkillManager::restoreSunflowerState);
    connect(restore_timers_[2], &QTimer::timeout, this, &SkillManager::restoreElegantState);
    connect(restore_timers_[3], &QTimer::timeout, this, &SkillManager::restoreDeerState);
    connect(restore_timers_[4], &QTimer::timeout, this, &SkillManager::restoreSteelBodyState);

    // 初始化状态映射
    steel_body_charge_states_.clear();
}

QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    if (!User || !User->is_using_skill()) return QPainterPath();

    int id = User->get_character_id();

    QPainterPath path;

    switch (id) {
        case 0: { // 藏狐嘤嘤 - 全屏范围
            // 使用游戏常量获取场景尺寸
            qreal scene_width = GameConstants::SCENE_WIDTH;
            qreal scene_height = GameConstants::SCENE_HEIGHT;

            // 创建覆盖全屏的矩形
            QRectF fullScreenRect(0, 0, scene_width, scene_height);
            path.addRect(fullScreenRect);
            break;
        }
        case 1:
            //向日葵女皇的技能范围
            break;
        case 2: {
            // 高雅人士 - 分身技能范围
            // 高雅人士的技能是生成分身，所以返回分身的伤害范围
            if (player_skill_states_.contains(User) && player_skill_states_[User].shadow_clones_active) {
                for (ShadowClone* clone : player_skill_states_[User].shadow_clones) {
                    if (clone && clone->isActive() && clone->getOwner() == User) {
                        QRectF damage_area = clone->getDamageArea();
                        path.addEllipse(damage_area);
                    }
                }
            }
        }
            break;
        case 3:
            // 择玉鹿 - 大山技能范围
            if (mountains_.contains(User) && mountains_[User].is_active) {
                QRectF mountain_rect = mountains_[User].pixmap_item->mapToScene(mountains_[User].pixmap_item->boundingRect()).boundingRect();
                path.addRect(mountain_rect);
            }
            break;
        case 4: {
            // 钢铁之躯 - 显示冲撞攻击范围
            if (steel_body_charge_states_.contains(User) && steel_body_charge_states_[User].active) {
                QRectF user_rect = User->mapToScene(User->get_collision_rect()).boundingRect();

                // 获取当前速度计算攻击范围
                qreal current_speed = qAbs(User->get_v_x());
                qreal speed_factor = qMin(current_speed / 400.0, 3.0);
                qreal extend_distance = 60.0 * speed_factor;

                QRectF damage_rect;
                if (User->is_facing_right()) {
                    damage_rect = QRectF(user_rect.x(), user_rect.y(),
                                        user_rect.width() + extend_distance, user_rect.height());
                } else {
                    damage_rect = QRectF(user_rect.x() - extend_distance, user_rect.y(),
                                        user_rect.width() + extend_distance, user_rect.height());
                }

                path.addRect(damage_rect);
            } else {
                path.addRect(User->mapToScene(User->get_collision_rect()).boundingRect());
            }
            break;
        }
        default:
            break;
    }

    return path;
}

// 触发瞬移
void SkillManager::triggerFoxShadowDash(player_entity* user) {
    if (!user || user->get_character_id() != 0) return;

    // 检查是否在技能持续期间并且可以瞬移（移除了冷却检查）
    if (!fox_shadow_dash_states_.contains(user) ||
        !fox_shadow_dash_states_[user].can_shadow_dash) {
        return;
        }

    // 开始淡出过程
    FoxShadowDashState& state = fox_shadow_dash_states_[user];
    state.is_fading = true;
    state.fade_timer = 0.0;
    user->setFadeState(player_entity::FadeState::FadeOut);

    qDebug() << "藏狐嘤嘤开始瞬移淡出效果";
}

void SkillManager::triggerFoxShadowDash(player_entity* user, player_entity* target) {
    if (!user || !target || target->is_dead()) return;

    // 检查是否在技能持续期间并且可以瞬移
    if (!fox_shadow_dash_states_.contains(user) ||
        !fox_shadow_dash_states_[user].can_shadow_dash) {
        return;
        }

    // 计算瞬移位置
    QPointF dash_position = calculateDashPosition(user, target);

    // 执行瞬移
    user->setPos(dash_position);

    // 重置速度避免滑动
    user->set_v_x(0.0);
    user->set_v_y(0.0);

    // 设置面向：始终面对对手
    QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();
    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

    qreal user_center_x = user_rect.center().x();
    qreal target_center_x = target_rect.center().x();

    bool should_face_right = (user_center_x < target_center_x);
    user->set_facing(should_face_right);
}

// 计算瞬移位置
QPointF SkillManager::calculateDashPosition(player_entity* user, player_entity* target) {
    if (!target) return user->pos();

    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();

    // 缩短瞬移距离，更靠近对手
    qreal dash_distance = target_rect.width() / 2 + user_rect.width() / 2 + 30;

    QPointF target_center = target_rect.center();

    // 首先尝试对手背后位置
    QPointF behind_position;
    if (target->is_facing_right()) {
        behind_position = QPointF(target_center.x() - dash_distance, target_rect.y());
    } else {
        behind_position = QPointF(target_center.x() + dash_distance - user_rect.width(), target_rect.y());
    }

    // 调整Y坐标
    behind_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    // 检查背后位置是否有效
    if (isValidPosition(behind_position)) {
        return behind_position;
    }

    // 背后位置无效，尝试对手面前位置（另一侧）
    QPointF front_position;
    if (target->is_facing_right()) {
        front_position = QPointF(target_center.x() + dash_distance - user_rect.width(), target_rect.y());
    } else {
        front_position = QPointF(target_center.x() - dash_distance, target_rect.y());
    }

    // 调整Y坐标
    front_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    // 检查面前位置是否有效
    if (isValidPosition(front_position)) {
        return front_position;
    }

    // 两个位置都无效，尝试侧面安全位置
    QPointF side_position;
    qreal side_distance = target_rect.width() + 20;

    // 选择有更多空间的一侧
    qreal left_space = target_center.x();
    qreal right_space = GameConstants::SCENE_WIDTH - target_center.x();

    if (left_space >= right_space) {
        side_position = QPointF(target_center.x() - side_distance, target_rect.y());
    } else {
        side_position = QPointF(target_center.x() + side_distance - user_rect.width(), target_rect.y());
    }

    // 调整Y坐标
    side_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    if (isValidPosition(side_position)) {
        qDebug() << "前后位置都无效，瞬移到对手侧面";
        return side_position;
    }

    // 所有位置都无效，返回当前位置
    qDebug() << "所有瞬移位置都无效，保持原位";
    return user->pos();
}

// 检查位置是否有效
bool SkillManager::isValidPosition(const QPointF& position) const {
    if (!player_manager_) return false;

    qreal scene_width = GameConstants::SCENE_WIDTH;
    qreal scene_height = GameConstants::SCENE_HEIGHT;

    // 基本边界检查
    if (position.x() < 0 || position.y() < 0 ||
        position.x() > scene_width || position.y() > scene_height) {
        return false;
        }

    // 获取玩家1来检查场景碰撞（因为我们需要一个玩家实体来调用碰撞检测）
    player_entity* temp_player = player_manager_->player1();
    if (!temp_player) return true; // 如果没有玩家，默认位置有效

    // 保存原始位置
    QPointF original_pos = temp_player->pos();

    // 临时设置位置来检测碰撞
    temp_player->setPos(position);

    // 检查水平碰撞
    qreal corrected_x = position.x();
    bool has_horizontal_collision = temp_player->check_horizontal_collision(position.x(), corrected_x);

    // 检查垂直碰撞
    qreal corrected_y = position.y();
    bool has_vertical_collision = temp_player->check_vertical_collision(position.y(), corrected_y);

    // 恢复原始位置
    temp_player->setPos(original_pos);

    // 如果有碰撞，位置无效
    return !has_horizontal_collision && !has_vertical_collision;
}

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    if (!User || !target) return;

    int id = User->get_character_id();
    Character::Stats stats = User->get_stats();
    switch (id) {
        case 0: { // 藏狐嘤嘤 - 青春领域
            // 获取角色属性中的技能持续时间
            qreal skill_duration = stats.skillDuration;

            // 更换背景图片
            emit changeBackground(1);

            // 悬空平台变色
            QColor foxColor(0, 200, 50);
            emit changePlatformColor(User->get_character_id(), foxColor);

            // 启用瞬移能力
            FoxShadowDashState& dash_state = fox_shadow_dash_states_[User];
            dash_state.can_shadow_dash = true;
            dash_state.shadow_dash_timer = skill_duration;
            dash_state.is_fading = false;     // 重置淡入淡出状态
            dash_state.fade_timer = 0.0;      // 重置淡入淡出计时器

            // 重置玩家透明度状态
            User->setFadeState(player_entity::FadeState::None);
            User->setOpacity(1.0);

            // 禁用对手的攻击和精力恢复
            if (target) {
                // 技能持续时间
                target->disable_attack(skill_duration);
                target->disable_energy_recovery(skill_duration);

                // 发射技能特效信号
                emit showSkillEffect(User->get_character_id(), 0);

                // 启动藏狐专属恢复计时器
                if (restore_timers_.contains(id) && restore_timers_[id]) {
                    if (restore_timers_[id]->isActive()) {
                        restore_timers_[id]->stop();
                    }
                    restore_timers_[id]->start(skill_duration * 1000);
                }

                // 保存被禁用的对手
                disabled_opponent_ = target;
            }

            qDebug() << "藏狐技能激活，瞬移状态设置，持续时间:" << skill_duration;
            break;
        }
        case 1: { // 向日葵女皇 - 女皇加冕
            // 发射技能特效信号
            emit showSkillEffect(User->get_character_id(), 1);

            // 向日葵女皇的技能逻辑在 player_entity 的 use_skill 中处理
            // 这里主要是视觉效果

            // 启动向日葵女皇专属恢复计时器
            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(stats.skillDuration * 1000);
            }

            qDebug() << "向日葵女皇技能激活，持续时间:" << stats.skillDuration;
            break;
        }
        case 2: { // 高雅人士 - 影流之主
            // 检查该玩家是否已经有活跃的分身
            if (!player_skill_states_.contains(User) ||
                !player_skill_states_[User].shadow_clones_active) {

                createShadowClones(User);
                player_skill_states_[User].shadow_clones_active = true;
                player_skill_states_[User].shadow_clone_timer = shadow_clone_duration_;

                // 应用控制倒置效果
                if (target) {
                    applyControlInversion(target);
                }

                // 发射技能特效信号
                emit showSkillEffect(User->get_character_id(), 2);

                // 启动高雅人士专属恢复计时器
                if (restore_timers_.contains(id) && restore_timers_[id]) {
                    if (restore_timers_[id]->isActive()) {
                        restore_timers_[id]->stop();
                    }
                    restore_timers_[id]->start(shadow_clone_duration_ * 1000);
                }
            }

            qDebug() << "高雅人士技能激活，分身持续时间:" << shadow_clone_duration_;
            break;
        }
        case 3: { // 择玉鹿 - 自然之灵
            if (!target) {return;}

            // 创建大山
            createMountain(User, target);

            // 发射技能特效信号
            emit showSkillEffect(User->get_character_id(), 3);

            // 启动择玉鹿专属恢复计时器
            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(Mountain::DURATION * 1000);
            }

            qDebug() << "择玉鹿技能激活，大山持续时间:" << Mountain::DURATION;
            break;
        }
        case 4: { // 钢铁之躯 - 铁蹄奔袭
            // 计算冲撞速度 - 使用更高的速度
            qreal dash_velocity = 4 * stats.dashDistance / stats.skillDuration;

            // 设置初始冲撞速度
            User->set_v_x(User->is_facing_right() ? dash_velocity : -dash_velocity);
            User->set_v_y(0.0);
            User->set_acc_x(0.0);

            // 初始化钢铁之躯冲撞状态
            SteelBodyChargeState& charge_state = steel_body_charge_states_[User];
            charge_state.active = true;
            charge_state.damage_timer = 0.0;
            charge_state.has_speed_boost = false;

            // 启动钢铁之躯专属恢复计时器
            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(stats.skillDuration * 1000);
            }

            qDebug() << "钢铁之躯冲撞技能激活，开始持续伤害检测，持续时间:" << stats.skillDuration;
            break;
        }
        default:
            break;
    }
}

bool SkillManager::successfulRelease(player_entity *User, player_entity *target) {
    int id = User->get_character_id();
    switch (id) {
        case 0:
            return true;
        case 1:
            return true;
        case 2:
            return true;
        case 3:
            return true;
        case 4:
            return true;
        default:
            return true;
    }
}


void SkillManager::checkSkill(player_entity *User, player_entity *target) {
    if (!User || !target || !User->is_using_skill() || target->is_dead()) return;

    // 更严格的重复应用检查
    if (skill_effect_applied_.contains(User)) {
        qDebug() << "技能效果已应用，直接返回";
        return;
    }

    int skillId = User->get_character_id();

    if (skillId == 0) {
        skillEffect(User, target);
        skill_effect_applied_.insert(User);
    } else if (skillId == 2 || skillId == 3) {
        // 高雅人士和择玉鹿的技能直接生效
        skillEffect(User, target);
        skill_effect_applied_.insert(User);
    } else {
        QPainterPath skill_hitbox = drawSkillHitbox(User);
        QPainterPath target_collision_rect;
        target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());

        if (skill_hitbox.intersects(target_collision_rect)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);  // 标记已应用
        }
    }

    // 对于钢铁之躯，我们需要持续检测伤害，所以不在这里标记为已应用
    // 删除重复的钢铁之躯技能调用逻辑

    // 更新控制倒置状态
    updateControlInversion(GameConstants::FRAME_RATE_MS / 1000.0);

    // 更新分身（如果该玩家的分身活跃）
    if (player_skill_states_.contains(User) &&
        player_skill_states_[User].shadow_clones_active) {
        updateShadowClones(User);
        }
}

void SkillManager::resetSkillEffect(player_entity *User) {
    if (!User) return;

    int characterId = User->get_character_id();

    // 根据角色ID调用对应的恢复函数
    switch (characterId) {
        case 0:
            restoreFoxState();
            break;
        case 1:
            restoreSunflowerState();
            break;
        case 2:
            restoreElegantState();
            break;
        case 3:
            restoreDeerState();
            break;
        case 4:
            restoreSteelBodyState();
            break;
        default:
            break;
    }

    // 停止对应角色的计时器
    if (restore_timers_.contains(characterId) && restore_timers_[characterId]) {
        restore_timers_[characterId]->stop();
    }
}

void SkillManager::restoreFoxState() {
    // 恢复背景图片
    emit restoreBackground();

    // 恢复平台颜色
    emit restorePlatformColor();

    // 恢复被禁用的对手状态
    if (disabled_opponent_) {
        disabled_opponent_->restore_all_abilities();
        disabled_opponent_ = nullptr;
    }

    // 只清理藏狐的瞬移状态（藏狐技能专属）
    for (auto it = fox_shadow_dash_states_.begin(); it != fox_shadow_dash_states_.end();) {
        player_entity* user = it.key();
        FoxShadowDashState& state = it.value();

        // 强制禁用瞬移能力
        state.can_shadow_dash = false;
        state.shadow_dash_timer = 0.0;

        qDebug() << "清理藏狐瞬移状态，玩家:" << (user ? user->get_character_id() : -1);
        it = fox_shadow_dash_states_.erase(it);
    }

    // 清理技能效果应用标记（只移除藏狐相关的）
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 0) { // 只清理藏狐
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }

    qDebug() << "藏狐技能状态已恢复";
}

// 新增：向日葵女皇状态恢复
void SkillManager::restoreSunflowerState() {
    // 向日葵女皇的技能状态清理
    // 目前向日葵女皇没有需要特殊清理的持续状态
    // 如果有，在这里添加

    // 清理技能效果应用标记（只移除向日葵女皇相关的）
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 1) { // 只清理向日葵女皇
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }

    qDebug() << "向日葵女皇技能状态已恢复";
}

// 新增：高雅人士状态恢复
void SkillManager::restoreElegantState() {
    // 高雅人士的技能状态清理 - 主要清理分身
    clearAllShadowClones();

    // 清理控制倒置效果
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.target) {
            state.active = false;
            state.timer = 0.0;
        }
        it = control_inversion_states_.erase(it);
    }

    // 清理技能效果应用标记（只移除高雅人士相关的）
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 2) { // 只清理高雅人士
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }

    qDebug() << "高雅人士技能状态已恢复";
}

// 新增：择玉鹿状态恢复
void SkillManager::restoreDeerState() {
    // 择玉鹿的技能状态清理 - 主要清理大山
    auto mountainUsers = mountains_.keys();
    for (player_entity* user : mountainUsers) {
        if (mountains_.contains(user)) {
            removeMountain(user);
        }
    }

    // 清理技能效果应用标记（只移除择玉鹿相关的）
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 3) { // 只清理择玉鹿
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }

    qDebug() << "择玉鹿技能状态已恢复";
}

// 新增：钢铁之躯状态恢复
void SkillManager::restoreSteelBodyState() {
    // 钢铁之躯的技能状态清理
    for (auto it = steel_body_charge_states_.begin(); it != steel_body_charge_states_.end();) {
        player_entity* user = it.key();
        SteelBodyChargeState& state = it.value();

        state.active = false;
        state.damage_timer = 0.0;
        state.has_speed_boost = false;

        it = steel_body_charge_states_.erase(it);
    }

    // 清理技能效果应用标记（只移除钢铁之躯相关的）
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 4) { // 只清理钢铁之躯
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }

    qDebug() << "钢铁之躯技能状态已恢复";
}

// 控制倒置相关函数实现
void SkillManager::applyControlInversion(player_entity* target) {
    if (!target) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = true;
    state.timer = shadow_clone_duration_; // 使用分身持续时间作为倒置持续时间
    state.target = target;

    qDebug() << "控制倒置效果应用于玩家" << target->get_character_id();
}

void SkillManager::removeControlInversion(player_entity* target) {
    if (!target || !control_inversion_states_.contains(target)) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = false;
    state.timer = 0.0;

    // 从映射中移除
    control_inversion_states_.remove(target);
}

void SkillManager::updateControlInversion(qreal delta_time) {
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.active && state.target) {
            state.timer -= delta_time;
            if (state.timer <= 0.0) {
                state.active = false;
                qDebug() << "控制倒置效果自然结束，玩家" << state.target->get_character_id();
                it = control_inversion_states_.erase(it);
                continue;
            }
        }
        ++it;
    }
}

bool SkillManager::isControlInverted(player_entity* target) const {
    return control_inversion_states_.contains(target) &&
           control_inversion_states_[target].active;
}

// 持续伤害更新方法
void SkillManager::updateContinuousEffects(qreal delta_time) {
    // 更新藏狐嘤嘤瞬移状态
    for (auto it = fox_shadow_dash_states_.begin(); it != fox_shadow_dash_states_.end();) {
        player_entity* user = it.key();
        FoxShadowDashState& state = it.value();

        if (!user || state.shadow_dash_timer <= 0.0) {
            // 状态过期，完全清理
            state.can_shadow_dash = false;
            state.shadow_dash_timer = 0.0;
            state.is_fading = false;
            state.fade_timer = 0.0;
            // 重置玩家透明度状态
            if (user) {
                user->setFadeState(player_entity::FadeState::None);
                user->setOpacity(1.0);
            }
            it = fox_shadow_dash_states_.erase(it);
            continue;
        }

        // 更新淡入淡出效果
        if (state.is_fading) {
            state.fade_timer += delta_time;

            if (user->getFadeState() == player_entity::FadeState::FadeOut) {
                // 淡出过程
                qreal progress = state.fade_timer / FoxShadowDashState::FADE_DURATION;
                qreal opacity = qMax(0.0, 1.0 - progress);
                user->setOpacity(opacity);

                if (state.fade_timer >= FoxShadowDashState::FADE_DURATION) {
                    // 淡出完成，执行瞬移
                    player_entity* target = getOpponent(user);
                    if (target) {
                        triggerFoxShadowDash(user, target);
                    }
                    // 切换到淡入状态
                    user->setFadeState(player_entity::FadeState::FadeIn);
                    state.fade_timer = 0.0;
                }
            } else if (user->getFadeState() == player_entity::FadeState::FadeIn) {
                // 淡入过程
                qreal progress = state.fade_timer / FoxShadowDashState::FADE_DURATION;
                qreal opacity = qMin(1.0, progress);
                user->setOpacity(opacity);

                if (state.fade_timer >= FoxShadowDashState::FADE_DURATION) {
                    // 淡入完成，结束淡入淡出
                    state.is_fading = false;
                    user->setFadeState(player_entity::FadeState::None);
                    user->setOpacity(1.0);
                    state.fade_timer = 0.0;
                }
            }
        }

        state.shadow_dash_timer -= delta_time;
        if (state.shadow_dash_timer <= 0.0) {
            state.can_shadow_dash = false;
            it = fox_shadow_dash_states_.erase(it);
            continue;
        }
        ++it;
    }

    // 更新钢铁之躯冲撞伤害
    for (auto it = steel_body_charge_states_.begin(); it != steel_body_charge_states_.end();) {
        player_entity* user = it.key();
        SteelBodyChargeState& state = it.value();

        if (!user || !user->is_using_skill() || !state.active) {
            // 技能结束或用户无效，清理状态
            it = steel_body_charge_states_.erase(it);
            continue;
        }

        player_entity* target = getOpponent(user);
        if (target) {
            updateSteelBodyCharge(user, target, delta_time);
        }
        ++it;
    }

    // === 修复：安全更新绿色大山 ===
    // 先复制keys，避免在循环过程中修改映射
    auto mountainUsers = mountains_.keys();
    for (player_entity* user : mountainUsers) {
        if (mountains_.contains(user)) { // 检查用户是否仍然存在
            updateMountain(user, delta_time);
        }
    }

    // 更新控制倒置状态
    updateControlInversion(delta_time);
}

// 钢铁之躯冲撞伤害检测实现
void SkillManager::updateSteelBodyCharge(player_entity* user, player_entity* target, qreal delta_time) {
    if (!user || !target || target->is_dead() || target->is_invincible()) {
        return;
    }

    SteelBodyChargeState& state = steel_body_charge_states_[user];
    state.damage_timer += delta_time;

    // 获取当前速度
    qreal current_speed = qAbs(user->get_v_x());

    // 应用速度上限
    qreal current_vx = user->get_v_x();
    if (qAbs(current_vx) > SteelBodyChargeState::MAX_SPEED_LIMIT) {
        if (current_vx > 0) {
            user->set_v_x(SteelBodyChargeState::MAX_SPEED_LIMIT);
        } else {
            user->set_v_x(-SteelBodyChargeState::MAX_SPEED_LIMIT);
        }
        qDebug() << "钢铁之躯达到速度上限:" << SteelBodyChargeState::MAX_SPEED_LIMIT;
    }

    // 检查伤害间隔
    if (state.damage_timer >= SteelBodyChargeState::DAMAGE_INTERVAL) {
        // 根据当前速度计算伤害范围和伤害值
        qreal speed_factor = qMin(current_speed / state.min_speed_for_damage, 3.0);
        qreal extend_distance = 50.0 * speed_factor;

        QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();
        QRectF damage_rect;

        if (user->is_facing_right()) {
            damage_rect = QRectF(user_rect.x(), user_rect.y(),
                                user_rect.width() + extend_distance, user_rect.height());
        } else {
            damage_rect = QRectF(user_rect.x() - extend_distance, user_rect.y(),
                                user_rect.width() + extend_distance, user_rect.height());
        }

        QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

        if (damage_rect.intersects(target_rect)) {
            // 基础伤害 + 速度加成伤害
            int base_damage = user->get_attack_damage() / 2;
            int speed_bonus_damage = static_cast<int>(base_damage * (speed_factor - 1.0));
            int total_damage = base_damage + speed_bonus_damage;

            target->take_damage(total_damage);

            // 击退效果也随速度增加
            qreal knockback_x = user->is_facing_right() ? 300.0 * speed_factor : -300.0 * speed_factor;
            qreal knockback_y = -300.0 * speed_factor;

            target->set_v_x(knockback_x);
            target->set_v_y(knockback_y);

            state.damage_timer = 0.0;

            qDebug() << "钢铁之躯冲撞造成伤害:" << total_damage
                     << "(基础:" << base_damage << ", 速度加成:" << speed_bonus_damage
                     << "), 速度:" << current_speed;
        }
    }
}

// 分身管理函数
void SkillManager::createShadowClones(player_entity* user) {
    if (!user) return;

    // 清理该玩家的旧分身
    clearShadowClones(user);

    // 初始化该玩家的技能状态（如果不存在）
    if (!player_skill_states_.contains(user)) {
        player_skill_states_[user] = PlayerSkillState();
    }

    // 计算分身位置偏移（相对于主体中心）
    qreal base_offset_x = user->get_width() * 0.5; // 基于碰撞框宽度

    QVector<QPointF> offsets = {
        QPointF(-base_offset_x, 55),
        QPointF(-base_offset_x, -55),
        QPointF(-base_offset_x * 2, 0),
        QPointF(base_offset_x, 55),
        QPointF(base_offset_x, -55),
        QPointF(base_offset_x * 2, 0),
        QPointF(0, 110),
        QPointF(0, -110)
    };

    // 获取用户所在的场景
    QGraphicsScene* scene = user->scene();
    if (!scene) return;

    // 获取本体的攻击特效帧
    QVector<QPixmap> attack_fx_frames = user->getAttackFxFrames();

    for (const QPointF& offset : offsets) {
        ShadowClone* clone = new ShadowClone(user, offset);

        // 为分身设置攻击特效
        if (!attack_fx_frames.isEmpty()) {
            clone->loadAttackFxFrames(attack_fx_frames);
            // 设置攻击特效尺寸与本体攻击范围一致
            Character::Stats stats = user->get_stats();
            clone->setAttackFxSize(QSize(stats.attackWidth, stats.attackHeight));
        }

        player_skill_states_[user].shadow_clones.append(clone);
        scene->addItem(clone);
    }
}

void SkillManager::updateShadowClones(player_entity* user) {
    if (!player_skill_states_.contains(user) ||
        !player_skill_states_[user].shadow_clones_active) {
        return;
        }

    PlayerSkillState& state = player_skill_states_[user];

    // 更新分身计时器
    state.shadow_clone_timer -= GameConstants::FRAME_RATE_MS / 1000.0;
    if (state.shadow_clone_timer <= 0.0) {
        // 技能结束，移除控制倒置效果
        player_entity* target = getOpponent(user);
        if (target) {
            removeControlInversion(target);
        }

        clearShadowClones(user);
        state.shadow_clones_active = false;
        return;
    }

    // 检查是否需要同步攻击
    bool shouldSyncAttack = false;
    if (user->is_attacking() && !state.last_attack_state) {
        shouldSyncAttack = true;

        // 调试信息
        qDebug() << "高雅人士本体攻击，触发分身同步攻击，本体朝向:" << (user->is_facing_right() ? "右" : "左");
    }
    state.last_attack_state = user->is_attacking();

    // 更新每个分身的位置和动画
    for (ShadowClone* clone : state.shadow_clones) {
        if (clone && clone->isActive()) {
            // 使用分身自己的拥有者来更新，而不是传入的user
            clone->updatePosition();
            clone->updateAnimation();

            // 同步攻击
            if (shouldSyncAttack) {
                clone->startAttack();

                // 调试信息
                qDebug() << "分身开始攻击，分身位置:" << clone->pos() << "，分身朝向:" << (user->is_facing_right() ? "右" : "左");
            }

            // 更新分身攻击状态
            clone->updateAttack(GameConstants::FRAME_RATE_MS / 1000.0);

            // 检查并造成伤害 - 目标应该是技能使用者的对手
            player_entity* target = getOpponent(clone->getOwner());
            if (target) {
                // 持续伤害
                clone->checkDamage(target, clone->getOwner()->get_attack_damage() / 10);

                // 修复攻击伤害：只在攻击开始时造成一次伤害
                if (clone->isAttacking() && !clone->hasDealtAttackDamage()) {
                    QRectF attack_range = clone->getAttackRange();
                    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

                    if (attack_range.intersects(target_rect)) {
                        int clone_damage = static_cast<int>(clone->getOwner()->get_attack_damage() * 0.1);
                        target->take_damage(clone_damage);
                        clone->setHasDealtAttackDamage(true);  // 标记已造成伤害

                        qDebug() << "分身攻击造成伤害:" << clone_damage;
                    }
                }

                // 在攻击结束时重置伤害标记
                if (!clone->isAttacking() && clone->hasDealtAttackDamage()) {
                    clone->setHasDealtAttackDamage(false);
                }
            }
        }
    }
}

void SkillManager::clearShadowClones(player_entity* user) {
    if (!player_skill_states_.contains(user)) return;

    PlayerSkillState& state = player_skill_states_[user];

    // 移除控制倒置效果
    player_entity* target = getOpponent(user);
    if (target) {
        removeControlInversion(target);
    }

    for (ShadowClone* clone : state.shadow_clones) {
        if (clone) {
            // 从场景中移除分身
            if (clone->scene()) {
                clone->scene()->removeItem(clone);
            }
            // 删除分身（会调用析构函数清理攻击特效）
            delete clone;
        }
    }
    state.shadow_clones.clear();
    state.shadow_clones_active = false;
    state.shadow_clone_timer = 0.0;
    state.last_attack_state = false;
}

void SkillManager::clearAllShadowClones() {
    // 只清理分身相关状态

    // 清理所有分身
    for (auto it = player_skill_states_.begin(); it != player_skill_states_.end(); ++it) {
        clearShadowClones(it.key());
    }
    player_skill_states_.clear();

    qDebug() << "所有分身已清理";
}

// 大山管理函数实现
void SkillManager::createMountain(player_entity* user, player_entity* target) {
    if (!user || !target) return;

    if (mountains_.contains(user)) {
        removeMountain(user);
    }

    Mountain& mountain = mountains_[user];
    mountain.owner = user;
    mountain.target = target;
    mountain.velocity_y = Mountain::INITIAL_VELOCITY;
    mountain.timer = Mountain::DURATION;
    mountain.is_active = true;
    mountain.has_landed = false;
    mountain.debuff_applied = false;
    mountain.debuff_timer = 0.0;

    // 计算大山初始位置：在目标正上方
    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    qreal mountain_x = target_rect.center().x() - Mountain::WIDTH / 2 + target_rect.width() / 2;
    qreal mountain_y = target_rect.top() - Mountain::HEIGHT - 200;

    // 创建大山图片项
    QPixmap mountainPixmap(":/characters/3/skill_mountain/0.png");
    if (mountainPixmap.isNull()) {
        qDebug() << "Failed to load mountain image!";
        return;
    }

    // 缩放图片到合适尺寸
    mountainPixmap = mountainPixmap.scaled(Mountain::WIDTH, Mountain::HEIGHT,
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation);

    mountain.pixmap_item = new QGraphicsPixmapItem(mountainPixmap);
    mountain.pixmap_item->setPos(mountain_x, mountain_y);
    mountain.pixmap_item->setZValue(10);

    // 设置透明度
    mountain.pixmap_item->setOpacity(0.7);

    // 添加到场景
    if (user->scene()) {
        user->scene()->addItem(mountain.pixmap_item);
    }

    qDebug() << "择玉鹿召唤图片大山，目标玩家:" << target->get_character_id();
}

void SkillManager::updateMountain(player_entity* user, qreal delta_time) {
    // 安全检查
    if (!mountains_.contains(user)) {return;}

    Mountain& mountain = mountains_[user];
    if (!mountain.is_active || !mountain.pixmap_item || !mountain.target) {
        removeMountain(user);
        return;
    }

    // 更新计时器
    mountain.timer -= delta_time;
    if (mountain.timer <= 0.0) {
        removeMountain(user);
        return;
    }

    // 更新debuff计时器
    mountain.debuff_timer -= delta_time;

    // 如果大山已经落地，只检查debuff效果
    if (mountain.has_landed) {
        // 检查目标是否还在大山下方，持续施加效果
        if (mountain.target && !mountain.target->is_dead()) {
            applyMountainEffect(mountain.target);

            // 应用持续debuff
            QRectF mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
            QRectF target_rect = mountain.target->mapToScene(mountain.target->get_collision_rect()).boundingRect();

            bool overlapping = mountain_rect.intersects(target_rect);

            if (overlapping) {
                // 检查是否需要应用新的debuff
                if (mountain.debuff_timer <= 0.0) {
                    // 应用debuff：减速50%，禁止跳跃，禁止冲刺，持续1.5秒
                    mountain.target->set_mountain_debuff(
                        Mountain::DEBUFF_SLOW,
                        Mountain::DEBUFF_NO_JUMP,
                        Mountain::DEBUFF_NO_DASH,
                        Mountain::DEBUFF_DURATION
                    );

                    // 重置debuff计时器
                    mountain.debuff_timer = Mountain::DEBUFF_INTERVAL;
                    mountain.debuff_applied = true;

                    qDebug() << "大山debuff应用到玩家" << mountain.target->get_character_id();
                }
            } else if (mountain.debuff_applied) {
                // 目标离开大山范围，debuff会自然过期
                mountain.debuff_applied = false;
            }
        }
        return; // 大山已经落地，不需要继续更新物理
    }

    // 保存前一帧的底部位置
    QRectF prev_mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
    qreal previous_bottom = prev_mountain_rect.bottom();

    // 应用重力
    mountain.velocity_y += Mountain::GRAVITY * delta_time;

    // 限制大山下落的最大速度
    if (mountain.velocity_y > Mountain::MAX_VELOCITY) {
        mountain.velocity_y = Mountain::MAX_VELOCITY;
    }

    // 更新大山位置
    qreal new_x = mountain.pixmap_item->x();
    qreal new_y = mountain.pixmap_item->y() + mountain.velocity_y * delta_time;
    mountain.pixmap_item->setPos(new_x, new_y);

    QRectF mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
    QRectF target_rect = mountain.target->mapToScene(mountain.target->get_collision_rect()).boundingRect();

    // 首次伤害检测
    if (!mountain.first_damage_applied && mountain_rect.intersects(target_rect)) {
        // 计算伤害：目标最大血量的20%
        int max_health = mountain.target->get_max_health();
        int damage = static_cast<int>(max_health * 0.2);

        // 造成伤害
        mountain.target->take_damage(damage);

        // 标记首次伤害已应用
        mountain.first_damage_applied = true;

        qDebug() << "大山首次碰撞造成伤害:" << damage << "点 (目标最大血量" << max_health << "的20%)";
    }

    // 改进压制逻辑
    // 只有当大山底部接触到目标底部时才开始压制
    if (!mountain.has_landed &&
        mountain_rect.bottom() >= target_rect.top() &&
        previous_bottom <= target_rect.top()) {

        // 施加压制效果
        applyMountainEffect(mountain.target);

        // 大山底部刚好接触目标底部
        qreal target_new_y = mountain_rect.bottom();

        // 地面碰撞检测
        qreal ground_corrected_y = target_new_y;
        bool would_collide_with_ground = checkTargetOnGroundDetailed(mountain.target, target_new_y, ground_corrected_y);

        if (would_collide_with_ground) {
            // 如果会与地面碰撞，使用地面修正后的位置
            // 确保目标不会掉到地面以下
            target_new_y = qMin(target_new_y, ground_corrected_y);

            // 调整大山位置，使其刚好压在目标上方
            qreal mountain_adjusted_y = target_new_y + target_rect.height() - mountain_rect.height();
            mountain.pixmap_item->setPos(mountain_rect.x(), mountain_adjusted_y);

            // 更新大山矩形
            mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();

            qDebug() << "目标在地面上，调整大山位置避免穿透";
        }

        // 设置目标位置
        mountain.target->setPos(mountain.target->x(), target_new_y);

        qDebug() << "大山开始压制目标，目标新位置:" << target_new_y;
    }

    // 持续压制时的位置更新
    if (mountain.target->is_mountain_effected() && mountain_rect.intersects(target_rect)) {
        // 大山底部刚好接触目标底部
        qreal target_new_y = mountain_rect.bottom();

        // 检查地面碰撞
        qreal ground_corrected_y = target_new_y;
        bool would_collide_with_ground = checkTargetOnGroundDetailed(mountain.target, target_new_y, ground_corrected_y);

        if (would_collide_with_ground) {
            // 确保目标不会掉到地面以下
            target_new_y = qMin(target_new_y, ground_corrected_y);
        }

        // 设置目标位置
        mountain.target->setPos(mountain.target->x(), target_new_y);
    }

    // 地面碰撞检测
    if (user->scene() && !mountain.has_landed) {
        // 碰撞检测
        if (checkMountainGroundCollision(mountain, mountain_rect, previous_bottom)) {
            mountain.has_landed = true;
            mountain.velocity_y = 0.0;
            qDebug() << "大山落地";
        }
    }
}

// 地面碰撞检测函数
bool SkillManager::checkMountainGroundCollision(Mountain& mountain, const QRectF& mountain_rect, qreal previous_bottom) {
    if (!mountain.owner || !mountain.owner->scene()) return false;

    // 检查大山底部是否接触到地面
    QList<QGraphicsItem*> items_below = mountain.owner->scene()->items(
        QPointF(mountain_rect.center().x(), mountain_rect.bottom() + 1)
    );

    for (QGraphicsItem* item : items_below) {
        Platform* platform = dynamic_cast<Platform*>(item);
        if (platform && platform->getType() == Platform::TerrainType::Ground) {
            QRectF platform_rect = platform->mapToScene(platform->boundingRect()).boundingRect();

            // 使用精确的碰撞检测逻辑
            // 当前帧大山底部 >= 平台顶部 且 前一帧大山底部 <= 平台顶部
            if (mountain_rect.bottom() >= platform_rect.top() &&
                previous_bottom <= platform_rect.top()) {

                // 修正位置，确保大山刚好在地面上方
                qreal corrected_y = platform_rect.top() - mountain_rect.height();
                mountain.pixmap_item->setPos(mountain_rect.x(), corrected_y);
                return true;
            }
        }
    }
    return false;
}

// 地面检测函数
bool SkillManager::checkTargetOnGroundDetailed(player_entity* target, qreal proposed_y, qreal& corrected_y) {
    if (!target || !target->scene()) return false;

    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    qreal current_bottom = target_rect.bottom();

    // 计算提议位置后的目标矩形
    QRectF proposed_rect = target_rect;
    proposed_rect.moveTop(proposed_y);

    // 检查目标下方是否有地面平台
    QList<QGraphicsItem*> items_below = target->scene()->items(proposed_rect);

    for (QGraphicsItem* item : items_below) {
        Platform* platform = dynamic_cast<Platform*>(item);
        if (platform && platform->getType() == Platform::TerrainType::Ground) {
            QRectF platform_rect = platform->mapToScene(platform->boundingRect()).boundingRect();

            // 检查目标底部是否接触到平台顶部
            if (proposed_rect.bottom() >= platform_rect.top() &&
                current_bottom <= platform_rect.top()) {

                // 计算修正后的位置：目标底部刚好在平台顶部
                corrected_y = platform_rect.top() - target_rect.height();
                return true;
            }
        }
    }

    return false;
}

void SkillManager::removeMountain(player_entity* user) {
    if (!mountains_.contains(user)) {
        qDebug() << "Warning: Trying to remove non-existent mountain for user";
        return;
    }

    Mountain& mountain = mountains_[user];

    // 移除效果
    if (mountain.target) {
        removeMountainEffect(mountain.target);

        // 强制移除任何活跃的debuff
        mountain.target->set_mountain_debuff(false, false, false, 0.0);
    }

    // 移除图形（图片项）
    if (mountain.pixmap_item) {
        if (mountain.pixmap_item->scene()) {
            mountain.pixmap_item->scene()->removeItem(mountain.pixmap_item);
        }
        delete mountain.pixmap_item;
        mountain.pixmap_item = nullptr;
    }

    // === 修复：在函数末尾从映射中移除 ===
    mountains_.remove(user);

    qDebug() << "图片大山消失，debuff已清理，玩家:" << (user ? user->get_character_id() : -1);
}

void SkillManager::applyMountainEffect(player_entity* target) {
    if (!target || target->is_dead()) return;

    // 设置大山压制效果标志
    target->set_mountain_effect(true);

    qDebug() << "大山压制效果生效";
}

void SkillManager::removeMountainEffect(player_entity* target) {
    if (!target) return;

    // 移除大山压制效果标志
    target->set_mountain_effect(false);

    qDebug() << "大山效果移除";
}

// 辅助函数：获取对手
player_entity* SkillManager::getOpponent(player_entity* user) {
    if (!player_manager_ || !user) return nullptr;

    // 获取两个玩家
    player_entity* p1 = player_manager_->player1();
    player_entity* p2 = player_manager_->player2();

    // 返回不是user的那个玩家
    if (p1 && p1 != user) return p1;
    if (p2 && p2 != user) return p2;

    return nullptr;
}