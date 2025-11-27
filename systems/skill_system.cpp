#include "skill_system.h"
#include "../common/debug_shape.h"
#include "../entities/platform_entity.h"
#include <QTimer>
#include <QGraphicsScene>
#include <QDebug>
#include <QRandomGenerator>

// ==================== ShadowClone 实现 ====================

ShadowClone::ShadowClone(player_entity* owner, const QPointF& offset, QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent), owner_(owner), offset_(offset), is_active_(true), damage_timer_(0.0) {

    clone_facing_right_ = owner_->is_facing_right();
    setOpacity(0.7);
    setZValue(owner_->zValue() - 1);

    attack_fx_item_ = new QGraphicsPixmapItem();
    attack_fx_item_->setZValue(1000);
    attack_fx_item_->setVisible(false);
    attack_fx_item_->setTransformOriginPoint(attack_fx_size_.width() / 2, attack_fx_size_.height() / 2);

    updatePosition();
    updateAnimation();
}

ShadowClone::~ShadowClone() {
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

    QPointF owner_pos = owner_->pos();
    QPointF adjusted_offset = offset_;

    if (!owner_->is_facing_right()) {
        adjusted_offset.setX(-offset_.x());
    }

    QPointF new_pos = owner_pos + adjusted_offset;
    setPos(new_pos);
    updateAttackFxPosition();
}

void ShadowClone::updateAnimation() {
    if (!is_active_ || !owner_) return;

    clone_facing_right_ = owner_->is_facing_right();
    QPixmap frame = owner_->getCurrentSpriteFrame();
    if (frame.isNull()) return;

    setPixmap(frame);
    const int w = frame.width(), h = frame.height();
    setOffset(-w/2.0, -h/2.0);
    setTransformOriginPoint(0.0, 0.0);
    setTransform(QTransform().scale(clone_facing_right_ ? 1.0 : -1.0, 1.0));

    QRectF collision_rect = owner_->get_collision_rect();
    const QPointF center = collision_rect.center();
    setPos(owner_->pos() + center);

    QPointF adjusted_offset = offset_;
    if (!clone_facing_right_) {
        adjusted_offset.setX(-offset_.x());
    }
    setPos(pos() + adjusted_offset);
    updateAttackFxPosition();
}

QRectF ShadowClone::getDamageArea() const {
    if (!is_active_) return QRectF();

    qreal radius = 80.0;
    QRectF bounds = boundingRect();
    QPointF center = pos() + bounds.center();
    return QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2);
}

void ShadowClone::checkDamage(player_entity* target, int damage) {
    if (!is_active_ || !target || target->is_dead()) return;

    damage_timer_ += GameConstants::FRAME_RATE_MS / 1000.0;
    if (damage_timer_ >= DAMAGE_INTERVAL) {
        QRectF damage_area = getDamageArea();
        QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

        if (damage_area.intersects(target_rect)) {
            target->take_damage(damage);
        }
        damage_timer_ = 0.0;
    }
}

void ShadowClone::startAttack() {
    if (!is_active_) return;

    is_attacking_ = true;
    attack_timer_ = attack_duration_;
    has_dealt_attack_damage_ = false;

    if (!attack_fx_frames_.isEmpty()) {
        attack_fx_frame_duration_ = attack_duration_ / attack_fx_frames_.size();
    } else {
        attack_fx_frame_duration_ = 0.05;
    }

    if (attack_fx_item_ && !attack_fx_frames_.isEmpty()) {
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
        if (attack_fx_item_) {
            attack_fx_item_->setVisible(false);
        }
        return;
    }

    attack_timer_ -= delta_time;

    if (attack_fx_item_ && attack_fx_item_->isVisible() && !attack_fx_frames_.isEmpty()) {
        attack_fx_timer_ += delta_time;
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
        if (attack_fx_item_) {
            attack_fx_item_->setVisible(false);
        }
        attack_fx_index_ = 0;
        attack_fx_timer_ = 0.0;
    }
}

QRectF ShadowClone::getAttackRange() const {
    if (!is_active_ || !is_attacking_) return QRectF();

    QRectF bounds = boundingRect();
    QPointF center = pos() + bounds.center();
    qreal attack_width = 80.0;
    qreal attack_height = 80.0;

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

void ShadowClone::loadAttackFxFrames(const QVector<QPixmap>& frames) {
    attack_fx_frames_ = frames;

    for (QPixmap& frame : attack_fx_frames_) {
        if (!frame.isNull()) {
            frame = frame.scaled(attack_fx_size_, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

    if (!attack_fx_frames_.isEmpty() && attack_fx_item_) {
        attack_fx_item_->setPixmap(attack_fx_frames_.first());
        updateAttackFxPosition();
    }
}

void ShadowClone::updateAttackFxPosition() {
    if (!attack_fx_item_ || !owner_) return;

    QRectF collision_rect = owner_->get_collision_rect();
    qreal clone_width = collision_rect.width();
    qreal clone_height = collision_rect.height();

    qreal offset_x, offset_y;
    if (clone_facing_right_) {
        offset_x = clone_width / 2;
    } else {
        offset_x =  attack_fx_size_.width();
    }

    offset_y = (clone_height - attack_fx_size_.height()) / 2 - clone_height / 2;
    QPointF local_pos(offset_x, offset_y);
    QPointF scene_pos = mapToScene(local_pos);

    attack_fx_item_->setPos(scene_pos);
    attack_fx_item_->setTransformOriginPoint(attack_fx_size_.width() / 2, attack_fx_size_.height() / 2);
    attack_fx_item_->setTransform(QTransform().scale(clone_facing_right_ ? 1.0 : -1.0, 1.0));
}

// ==================== SkillManager 核心功能 ====================

SkillManager::SkillManager(QObject *parent): QObject(parent) {
    for (int i = 0; i < 5; ++i) {
        QTimer* timer = new QTimer(this);
        timer->setSingleShot(true);
        restore_timers_[i] = timer;
    }

    connect(restore_timers_[0], &QTimer::timeout, this, &SkillManager::restoreFoxState);
    connect(restore_timers_[1], &QTimer::timeout, this, &SkillManager::restoreSunflowerState);
    connect(restore_timers_[2], &QTimer::timeout, this, &SkillManager::restoreElegantState);
    connect(restore_timers_[3], &QTimer::timeout, this, &SkillManager::restoreDeerState);
    connect(restore_timers_[4], &QTimer::timeout, this, &SkillManager::restoreSteelBodyState);

    steel_body_charge_states_.clear();
}

QPainterPath SkillManager::drawSkillHitbox(player_entity *User) {
    if (!User || !User->is_using_skill()) return QPainterPath();

    int id = User->get_character_id();
    QPainterPath path;

    switch (id) {
        case 0: {
            qreal scene_width = GameConstants::SCENE_WIDTH;
            qreal scene_height = GameConstants::SCENE_HEIGHT;
            QRectF fullScreenRect(0, 0, scene_width, scene_height);
            path.addRect(fullScreenRect);
            break;
        }
        case 1:
            break;
        case 2: {
            if (player_skill_states_.contains(User) && player_skill_states_[User].shadow_clones_active) {
                for (ShadowClone* clone : player_skill_states_[User].shadow_clones) {
                    if (clone && clone->isActive() && clone->getOwner() == User) {
                        QRectF damage_area = clone->getDamageArea();
                        path.addEllipse(damage_area);
                    }
                }
            }
            break;
        }
        case 3: {
            if (mountains_.contains(User) && mountains_[User].is_active) {
                QRectF mountain_rect = mountains_[User].pixmap_item->mapToScene(mountains_[User].pixmap_item->boundingRect()).boundingRect();
                path.addRect(mountain_rect);
            }
            break;
        }
        case 4: {
            if (steel_body_charge_states_.contains(User) && steel_body_charge_states_[User].active) {
                QRectF user_rect = User->mapToScene(User->get_collision_rect()).boundingRect();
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

void SkillManager::skillEffect(player_entity *User, player_entity *target) {
    if (!User || !target) return;

    int id = User->get_character_id();
    Character::Stats stats = User->get_stats();

    switch (id) {
        case 0: {
            qreal skill_duration = stats.skillDuration;
            emit changeBackground(1);
            QColor foxColor(0, 200, 50);
            emit changePlatformColor(User->get_character_id(), foxColor);

            FoxShadowDashState& dash_state = fox_shadow_dash_states_[User];
            dash_state.can_shadow_dash = true;
            dash_state.shadow_dash_timer = skill_duration;
            dash_state.is_fading = false;
            dash_state.fade_timer = 0.0;

            User->setFadeState(player_entity::FadeState::None);
            User->setOpacity(1.0);

            if (target) {
                target->disable_attack(skill_duration);
                target->disable_energy_recovery(skill_duration);
                emit showSkillEffect(User->get_character_id(), 0);

                if (restore_timers_.contains(id) && restore_timers_[id]) {
                    if (restore_timers_[id]->isActive()) {
                        restore_timers_[id]->stop();
                    }
                    restore_timers_[id]->start(skill_duration * 1000);
                }
                disabled_opponent_ = target;
            }
            break;
        }
        case 1: {
            emit showSkillEffect(User->get_character_id(), 1);
            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(stats.skillDuration * 1000);
            }
            break;
        }
        case 2: {
            if (!player_skill_states_.contains(User) ||
                !player_skill_states_[User].shadow_clones_active) {
                createShadowClones(User);
                player_skill_states_[User].shadow_clones_active = true;
                player_skill_states_[User].shadow_clone_timer = shadow_clone_duration_;

                if (target) {
                    applyControlInversion(target);
                }
                emit showSkillEffect(User->get_character_id(), 2);

                if (restore_timers_.contains(id) && restore_timers_[id]) {
                    if (restore_timers_[id]->isActive()) {
                        restore_timers_[id]->stop();
                    }
                    restore_timers_[id]->start(shadow_clone_duration_ * 1000);
                }
            }
            break;
        }
        case 3: {
            if (!target) {return;}
            createMountain(User, target);
            emit showSkillEffect(User->get_character_id(), 3);

            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(Mountain::DURATION * 1000);
            }
            break;
        }
        case 4: {
            qreal dash_velocity = 4 * stats.dashDistance / stats.skillDuration;
            User->set_v_x(User->is_facing_right() ? dash_velocity : -dash_velocity);
            User->set_v_y(0.0);
            User->set_acc_x(0.0);

            SteelBodyChargeState& charge_state = steel_body_charge_states_[User];
            charge_state.active = true;
            charge_state.damage_timer = 0.0;
            charge_state.has_speed_boost = false;

            if (restore_timers_.contains(id) && restore_timers_[id]) {
                if (restore_timers_[id]->isActive()) {
                    restore_timers_[id]->stop();
                }
                restore_timers_[id]->start(stats.skillDuration * 1000);
            }
            break;
        }
        default:
            break;
    }
}

bool SkillManager::successfulRelease(player_entity *User, player_entity *target) {
    int id = User->get_character_id();
    switch (id) {
        case 0: return true;
        case 1: return true;
        case 2: return true;
        case 3: return true;
        case 4: return true;
        default: return true;
    }
}

void SkillManager::checkSkill(player_entity *User, player_entity *target) {
    if (!User || !target || !User->is_using_skill() || target->is_dead()) return;

    if (skill_effect_applied_.contains(User)) {
        return;
    }

    int skillId = User->get_character_id();

    if (skillId == 0) {
        skillEffect(User, target);
        skill_effect_applied_.insert(User);
    } else if (skillId == 2 || skillId == 3) {
        skillEffect(User, target);
        skill_effect_applied_.insert(User);
    } else {
        QPainterPath skill_hitbox = drawSkillHitbox(User);
        QPainterPath target_collision_rect;
        target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());

        if (skill_hitbox.intersects(target_collision_rect)) {
            skillEffect(User, target);
            skill_effect_applied_.insert(User);
        }
    }

    updateControlInversion(GameConstants::FRAME_RATE_MS / 1000.0);

    if (player_skill_states_.contains(User) &&
        player_skill_states_[User].shadow_clones_active) {
        updateShadowClones(User);
    }
}

void SkillManager::resetSkillEffect(player_entity *User) {
    if (!User) return;

    int characterId = User->get_character_id();
    switch (characterId) {
        case 0: restoreFoxState(); break;
        case 1: restoreSunflowerState(); break;
        case 2: restoreElegantState(); break;
        case 3: restoreDeerState(); break;
        case 4: restoreSteelBodyState(); break;
        default: break;
    }

    if (restore_timers_.contains(characterId) && restore_timers_[characterId]) {
        restore_timers_[characterId]->stop();
    }
}

// ==================== 状态恢复函数 ====================

void SkillManager::restoreFoxState() {
    emit restoreBackground();
    emit restorePlatformColor();

    if (disabled_opponent_) {
        disabled_opponent_->restore_all_abilities();
        disabled_opponent_ = nullptr;
    }

    // 在清除状态前，先重置所有藏狐玩家的透明度和淡入淡出状态
    for (auto it = fox_shadow_dash_states_.begin(); it != fox_shadow_dash_states_.end();) {
        player_entity* user = it.key();
        FoxShadowDashState& state = it.value();

        // 确保玩家透明度被重置
        if (user) {
            user->setFadeState(player_entity::FadeState::None);
            user->setOpacity(1.0);
        }

        state.can_shadow_dash = false;
        state.shadow_dash_timer = 0.0;
        state.is_fading = false;
        state.fade_timer = 0.0;
        it = fox_shadow_dash_states_.erase(it);
    }

    // 额外遍历所有玩家，确保藏狐角色的透明度被重置
    if (player_manager_) {
        player_entity* p1 = player_manager_->player1();
        player_entity* p2 = player_manager_->player2();

        if (p1 && p1->get_character_id() == 0) {
            p1->setFadeState(player_entity::FadeState::None);
            p1->setOpacity(1.0);
        }
        if (p2 && p2->get_character_id() == 0) {
            p2->setFadeState(player_entity::FadeState::None);
            p2->setOpacity(1.0);
        }
    }

    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 0) {
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }
}

void SkillManager::restoreSunflowerState() {
    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 1) {
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }
}

void SkillManager::restoreElegantState() {
    clearAllShadowClones();
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.target) {
            state.active = false;
            state.timer = 0.0;
        }
        it = control_inversion_states_.erase(it);
    }

    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 2) {
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }
}

void SkillManager::restoreDeerState() {
    auto mountainUsers = mountains_.keys();
    for (player_entity* user : mountainUsers) {
        if (mountains_.contains(user)) {
            removeMountain(user);
        }
    }

    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 3) {
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }
}

void SkillManager::restoreSteelBodyState() {
    for (auto it = steel_body_charge_states_.begin(); it != steel_body_charge_states_.end();) {
        player_entity* user = it.key();
        SteelBodyChargeState& state = it.value();
        state.active = false;
        state.damage_timer = 0.0;
        state.has_speed_boost = false;
        it = steel_body_charge_states_.erase(it);
    }

    QSet<player_entity*> toRemove;
    for (player_entity* user : skill_effect_applied_) {
        if (user && user->get_character_id() == 4) {
            toRemove.insert(user);
        }
    }
    for (player_entity* user : toRemove) {
        skill_effect_applied_.remove(user);
    }
}

void SkillManager::clearAllSkills() {
    // 停止所有定时器
    clearAllTimers();

    // 清理所有大山
    auto mountainUsers = mountains_.keys();
    for (player_entity* user : mountainUsers) {
        removeMountain(user);
    }
    mountains_.clear();

    // 清理所有分身
    clearAllShadowClones();

    // 清理所有状态
    steel_body_charge_states_.clear();
    fox_shadow_dash_states_.clear();
    control_inversion_states_.clear();
    skill_effect_applied_.clear();

    // 重置背景和平台颜色
    emit restoreBackground();
    emit restorePlatformColor();

    // 重置对手状态
    if (disabled_opponent_) {
        disabled_opponent_->restore_all_abilities();
        disabled_opponent_ = nullptr;
    }
}

void SkillManager::clearAllTimers() {
    // 停止所有恢复定时器
    for (QTimer* timer : restore_timers_) {
        if (timer && timer->isActive()) {
            timer->stop();
        }
    }

    // 如果有其他定时器也要停止
    if (restore_timer_ && restore_timer_->isActive()) {
        restore_timer_->stop();
    }
}

// ==================== 控制倒置功能 ====================

void SkillManager::applyControlInversion(player_entity* target) {
    if (!target) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = true;
    state.timer = shadow_clone_duration_;
    state.target = target;
}

void SkillManager::removeControlInversion(player_entity* target) {
    if (!target || !control_inversion_states_.contains(target)) return;

    ControlInversionState& state = control_inversion_states_[target];
    state.active = false;
    state.timer = 0.0;
    control_inversion_states_.remove(target);
}

void SkillManager::updateControlInversion(qreal delta_time) {
    for (auto it = control_inversion_states_.begin(); it != control_inversion_states_.end();) {
        ControlInversionState& state = it.value();
        if (state.active && state.target) {
            state.timer -= delta_time;
            if (state.timer <= 0.0) {
                state.active = false;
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

// ==================== 持续效果更新 ====================

void SkillManager::updateContinuousEffects(qreal delta_time) {
    // 更新藏狐嘤嘤瞬移状态
    for (auto it = fox_shadow_dash_states_.begin(); it != fox_shadow_dash_states_.end();) {
        player_entity* user = it.key();
        FoxShadowDashState& state = it.value();

        if (!user || state.shadow_dash_timer <= 0.0) {
            if (user) {
                user->setFadeState(player_entity::FadeState::None);
                user->setOpacity(1.0);
            }
            it = fox_shadow_dash_states_.erase(it);
            continue;
        }

        if (state.is_fading) {
            state.fade_timer += delta_time;
            if (user->getFadeState() == player_entity::FadeState::FadeOut) {
                qreal progress = state.fade_timer / FoxShadowDashState::FADE_DURATION;
                qreal opacity = qMax(0.0, 1.0 - progress);
                user->setOpacity(opacity);

                if (state.fade_timer >= FoxShadowDashState::FADE_DURATION) {
                    player_entity* target = getOpponent(user);
                    if (target) {
                        triggerFoxShadowDash(user, target);
                    }
                    user->setFadeState(player_entity::FadeState::FadeIn);
                    state.fade_timer = 0.0;
                }
            } else if (user->getFadeState() == player_entity::FadeState::FadeIn) {
                qreal progress = state.fade_timer / FoxShadowDashState::FADE_DURATION;
                qreal opacity = qMin(1.0, progress);
                user->setOpacity(opacity);

                if (state.fade_timer >= FoxShadowDashState::FADE_DURATION) {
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
            // 计时器结束时重置透明度
            if (user) {
                user->setFadeState(player_entity::FadeState::None);
                user->setOpacity(1.0);
            }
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
            it = steel_body_charge_states_.erase(it);
            continue;
        }

        player_entity* target = getOpponent(user);
        if (target) {
            updateSteelBodyCharge(user, target, delta_time);
        }
        ++it;
    }

    // 更新绿色大山
    auto mountainUsers = mountains_.keys();
    for (player_entity* user : mountainUsers) {
        if (mountains_.contains(user)) {
            updateMountain(user, delta_time);
        }
    }

    updateControlInversion(delta_time);
}

void SkillManager::updateSteelBodyCharge(player_entity* user, player_entity* target, qreal delta_time) {
    if (!user || !target || target->is_dead() || target->is_invincible()) {
        return;
    }

    SteelBodyChargeState& state = steel_body_charge_states_[user];
    state.damage_timer += delta_time;
    qreal current_speed = qAbs(user->get_v_x());

    qreal current_vx = user->get_v_x();
    if (qAbs(current_vx) > SteelBodyChargeState::MAX_SPEED_LIMIT) {
        if (current_vx > 0) {
            user->set_v_x(SteelBodyChargeState::MAX_SPEED_LIMIT);
        } else {
            user->set_v_x(-SteelBodyChargeState::MAX_SPEED_LIMIT);
        }
    }

    if (state.damage_timer >= SteelBodyChargeState::DAMAGE_INTERVAL) {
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
            int base_damage = user->get_attack_damage() / 2;
            int speed_bonus_damage = static_cast<int>(base_damage * (speed_factor - 1.0));
            int total_damage = base_damage + speed_bonus_damage;

            target->take_damage(total_damage);
            qreal knockback_x = user->is_facing_right() ? 300.0 * speed_factor : -300.0 * speed_factor;
            qreal knockback_y = -300.0 * speed_factor;

            target->set_v_x(knockback_x);
            target->set_v_y(knockback_y);
            state.damage_timer = 0.0;
        }
    }
}

// ==================== 分身管理 ====================

void SkillManager::createShadowClones(player_entity* user) {
    if (!user) return;

    clearShadowClones(user);
    if (!player_skill_states_.contains(user)) {
        player_skill_states_[user] = PlayerSkillState();
    }

    qreal base_offset_x = user->get_width() * 0.5;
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

    QGraphicsScene* scene = user->scene();
    if (!scene) return;

    QVector<QPixmap> attack_fx_frames = user->getAttackFxFrames();

    for (const QPointF& offset : offsets) {
        ShadowClone* clone = new ShadowClone(user, offset);
        if (!attack_fx_frames.isEmpty()) {
            clone->loadAttackFxFrames(attack_fx_frames);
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
    state.shadow_clone_timer -= GameConstants::FRAME_RATE_MS / 1000.0;
    if (state.shadow_clone_timer <= 0.0) {
        player_entity* target = getOpponent(user);
        if (target) {
            removeControlInversion(target);
        }
        clearShadowClones(user);
        state.shadow_clones_active = false;
        return;
    }

    bool shouldSyncAttack = false;
    if (user->is_attacking() && !state.last_attack_state) {
        shouldSyncAttack = true;
    }
    state.last_attack_state = user->is_attacking();

    for (ShadowClone* clone : state.shadow_clones) {
        if (clone && clone->isActive()) {
            clone->updatePosition();
            clone->updateAnimation();

            if (shouldSyncAttack) {
                clone->startAttack();
            }

            clone->updateAttack(GameConstants::FRAME_RATE_MS / 1000.0);
            player_entity* target = getOpponent(clone->getOwner());

            if (target) {
                clone->checkDamage(target, clone->getOwner()->get_attack_damage() / 10);

                if (clone->isAttacking() && !clone->hasDealtAttackDamage()) {
                    QRectF attack_range = clone->getAttackRange();
                    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

                    if (attack_range.intersects(target_rect)) {
                        int clone_damage = static_cast<int>(clone->getOwner()->get_attack_damage() * 0.1);
                        target->take_damage(clone_damage);
                        clone->setHasDealtAttackDamage(true);
                    }
                }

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
    player_entity* target = getOpponent(user);
    if (target) {
        removeControlInversion(target);
    }

    for (ShadowClone* clone : state.shadow_clones) {
        if (clone) {
            if (clone->scene()) {
                clone->scene()->removeItem(clone);
            }
            delete clone;
        }
    }
    state.shadow_clones.clear();
    state.shadow_clones_active = false;
    state.shadow_clone_timer = 0.0;
    state.last_attack_state = false;
}

void SkillManager::clearAllShadowClones() {
    for (auto it = player_skill_states_.begin(); it != player_skill_states_.end(); ++it) {
        clearShadowClones(it.key());
    }
    player_skill_states_.clear();
}

// ==================== 瞬移功能 ====================

void SkillManager::triggerFoxShadowDash(player_entity* user) {
    if (!user || user->get_character_id() != 0) return;

    if (!fox_shadow_dash_states_.contains(user) ||
        !fox_shadow_dash_states_[user].can_shadow_dash) {
        return;
    }

    FoxShadowDashState& state = fox_shadow_dash_states_[user];
    state.is_fading = true;
    state.fade_timer = 0.0;
    user->setFadeState(player_entity::FadeState::FadeOut);
}

void SkillManager::triggerFoxShadowDash(player_entity* user, player_entity* target) {
    if (!user || !target || target->is_dead()) return;

    if (!fox_shadow_dash_states_.contains(user) ||
        !fox_shadow_dash_states_[user].can_shadow_dash) {
        return;
    }

    QPointF dash_position = calculateDashPosition(user, target);
    user->setPos(dash_position);
    user->set_v_x(0.0);
    user->set_v_y(0.0);

    QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();
    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();

    qreal user_center_x = user_rect.center().x();
    qreal target_center_x = target_rect.center().x();
    bool should_face_right = (user_center_x < target_center_x);
    user->set_facing(should_face_right);
}

QPointF SkillManager::calculateDashPosition(player_entity* user, player_entity* target) {
    if (!target) return user->pos();

    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    QRectF user_rect = user->mapToScene(user->get_collision_rect()).boundingRect();
    qreal dash_distance = target_rect.width() / 2 + user_rect.width() / 2 + 30;
    QPointF target_center = target_rect.center();

    QPointF behind_position;
    if (target->is_facing_right()) {
        behind_position = QPointF(target_center.x() - dash_distance, target_rect.y());
    } else {
        behind_position = QPointF(target_center.x() + dash_distance - user_rect.width(), target_rect.y());
    }
    behind_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    if (isValidPosition(behind_position)) {
        return behind_position;
    }

    QPointF front_position;
    if (target->is_facing_right()) {
        front_position = QPointF(target_center.x() + dash_distance - user_rect.width(), target_rect.y());
    } else {
        front_position = QPointF(target_center.x() - dash_distance, target_rect.y());
    }
    front_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    if (isValidPosition(front_position)) {
        return front_position;
    }

    QPointF side_position;
    qreal side_distance = target_rect.width() + 20;
    qreal left_space = target_center.x();
    qreal right_space = GameConstants::SCENE_WIDTH - target_center.x();

    if (left_space >= right_space) {
        side_position = QPointF(target_center.x() - side_distance, target_rect.y());
    } else {
        side_position = QPointF(target_center.x() + side_distance - user_rect.width(), target_rect.y());
    }
    side_position.setY(target_rect.y() + (target_rect.height() - user_rect.height()) / 2);

    if (isValidPosition(side_position)) {
        return side_position;
    }

    return user->pos();
}

bool SkillManager::isValidPosition(const QPointF& position) const {
    if (!player_manager_) return false;

    qreal scene_width = GameConstants::SCENE_WIDTH;
    qreal scene_height = GameConstants::SCENE_HEIGHT;

    if (position.x() < 0 || position.y() < 0 ||
        position.x() > scene_width || position.y() > scene_height) {
        return false;
    }

    player_entity* temp_player = player_manager_->player1();
    if (!temp_player) return true;

    QPointF original_pos = temp_player->pos();
    temp_player->setPos(position);

    qreal corrected_x = position.x();
    bool has_horizontal_collision = temp_player->check_horizontal_collision(position.x(), corrected_x);

    qreal corrected_y = position.y();
    bool has_vertical_collision = temp_player->check_vertical_collision(position.y(), corrected_y);

    temp_player->setPos(original_pos);
    return !has_horizontal_collision && !has_vertical_collision;
}

// ==================== 大山管理 ====================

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

    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    qreal mountain_x = target_rect.center().x() - Mountain::WIDTH / 2 + target_rect.width() / 2;
    qreal mountain_y = target_rect.top() - Mountain::HEIGHT - 200;

    QPixmap mountainPixmap(":/characters/3/skill_mountain/0.png");
    if (mountainPixmap.isNull()) {
        return;
    }

    mountainPixmap = mountainPixmap.scaled(Mountain::WIDTH, Mountain::HEIGHT,
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation);

    mountain.pixmap_item = new QGraphicsPixmapItem(mountainPixmap);
    mountain.pixmap_item->setPos(mountain_x, mountain_y);
    mountain.pixmap_item->setZValue(10);
    mountain.pixmap_item->setOpacity(0.7);

    if (user->scene()) {
        user->scene()->addItem(mountain.pixmap_item);
    }
}

void SkillManager::updateMountain(player_entity* user, qreal delta_time) {
    if (!mountains_.contains(user)) {return;}

    Mountain& mountain = mountains_[user];
    if (!mountain.is_active || !mountain.pixmap_item || !mountain.target) {
        removeMountain(user);
        return;
    }

    mountain.timer -= delta_time;
    if (mountain.timer <= 0.0) {
        removeMountain(user);
        return;
    }

    mountain.debuff_timer -= delta_time;

    if (mountain.has_landed) {
        if (mountain.target && !mountain.target->is_dead()) {
            applyMountainEffect(mountain.target);
            QRectF mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
            QRectF target_rect = mountain.target->mapToScene(mountain.target->get_collision_rect()).boundingRect();

            bool overlapping = mountain_rect.intersects(target_rect);
            if (overlapping) {
                if (mountain.debuff_timer <= 0.0) {
                    mountain.target->set_mountain_debuff(
                        Mountain::DEBUFF_SLOW,
                        Mountain::DEBUFF_NO_JUMP,
                        Mountain::DEBUFF_NO_DASH,
                        Mountain::DEBUFF_DURATION
                    );
                    mountain.debuff_timer = Mountain::DEBUFF_INTERVAL;
                    mountain.debuff_applied = true;
                }
            } else if (mountain.debuff_applied) {
                mountain.debuff_applied = false;
            }
        }
        return;
    }

    QRectF prev_mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
    qreal previous_bottom = prev_mountain_rect.bottom();

    mountain.velocity_y += Mountain::GRAVITY * delta_time;
    if (mountain.velocity_y > Mountain::MAX_VELOCITY) {
        mountain.velocity_y = Mountain::MAX_VELOCITY;
    }

    qreal new_x = mountain.pixmap_item->x();
    qreal new_y = mountain.pixmap_item->y() + mountain.velocity_y * delta_time;
    mountain.pixmap_item->setPos(new_x, new_y);

    QRectF mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
    QRectF target_rect = mountain.target->mapToScene(mountain.target->get_collision_rect()).boundingRect();

    if (!mountain.first_damage_applied && mountain_rect.intersects(target_rect)) {
        int max_health = mountain.target->get_max_health();
        int damage = static_cast<int>(max_health * 0.2);
        mountain.target->take_damage(damage);
        mountain.first_damage_applied = true;
    }

    if (!mountain.has_landed &&
        mountain_rect.bottom() >= target_rect.top() &&
        previous_bottom <= target_rect.top()) {

        applyMountainEffect(mountain.target);
        qreal target_new_y = mountain_rect.bottom();

        qreal ground_corrected_y = target_new_y;
        bool would_collide_with_ground = checkTargetOnGroundDetailed(mountain.target, target_new_y, ground_corrected_y);

        if (would_collide_with_ground) {
            target_new_y = qMin(target_new_y, ground_corrected_y);
            qreal mountain_adjusted_y = target_new_y + target_rect.height() - mountain_rect.height();
            mountain.pixmap_item->setPos(mountain_rect.x(), mountain_adjusted_y);
            mountain_rect = mountain.pixmap_item->mapToScene(mountain.pixmap_item->boundingRect()).boundingRect();
        }

        mountain.target->setPos(mountain.target->x(), target_new_y);
    }

    if (mountain.target->is_mountain_effected() && mountain_rect.intersects(target_rect)) {
        qreal target_new_y = mountain_rect.bottom();
        qreal ground_corrected_y = target_new_y;
        bool would_collide_with_ground = checkTargetOnGroundDetailed(mountain.target, target_new_y, ground_corrected_y);

        if (would_collide_with_ground) {
            target_new_y = qMin(target_new_y, ground_corrected_y);
        }
        mountain.target->setPos(mountain.target->x(), target_new_y);
    }

    if (user->scene() && !mountain.has_landed) {
        if (checkMountainGroundCollision(mountain, mountain_rect, previous_bottom)) {
            mountain.has_landed = true;
            mountain.velocity_y = 0.0;
        }
    }
}

bool SkillManager::checkMountainGroundCollision(Mountain& mountain, const QRectF& mountain_rect, qreal previous_bottom) {
    if (!mountain.owner || !mountain.owner->scene()) return false;

    QList<QGraphicsItem*> items_below = mountain.owner->scene()->items(
        QPointF(mountain_rect.center().x(), mountain_rect.bottom() + 1)
    );

    for (QGraphicsItem* item : items_below) {
        Platform* platform = dynamic_cast<Platform*>(item);
        if (platform && platform->getType() == Platform::TerrainType::Ground) {
            QRectF platform_rect = platform->mapToScene(platform->boundingRect()).boundingRect();

            if (mountain_rect.bottom() >= platform_rect.top() &&
                previous_bottom <= platform_rect.top()) {

                qreal corrected_y = platform_rect.top() - mountain_rect.height();
                mountain.pixmap_item->setPos(mountain_rect.x(), corrected_y);
                return true;
            }
        }
    }
    return false;
}

bool SkillManager::checkTargetOnGroundDetailed(player_entity* target, qreal proposed_y, qreal& corrected_y) {
    if (!target || !target->scene()) return false;

    QRectF target_rect = target->mapToScene(target->get_collision_rect()).boundingRect();
    qreal current_bottom = target_rect.bottom();
    QRectF proposed_rect = target_rect;
    proposed_rect.moveTop(proposed_y);

    QList<QGraphicsItem*> items_below = target->scene()->items(proposed_rect);

    for (QGraphicsItem* item : items_below) {
        Platform* platform = dynamic_cast<Platform*>(item);
        if (platform && platform->getType() == Platform::TerrainType::Ground) {
            QRectF platform_rect = platform->mapToScene(platform->boundingRect()).boundingRect();

            if (proposed_rect.bottom() >= platform_rect.top() &&
                current_bottom <= platform_rect.top()) {

                corrected_y = platform_rect.top() - target_rect.height();
                return true;
            }
        }
    }
    return false;
}

void SkillManager::removeMountain(player_entity* user) {
    if (!mountains_.contains(user)) {
        return;
    }

    Mountain& mountain = mountains_[user];
    if (mountain.target) {
        removeMountainEffect(mountain.target);
        mountain.target->set_mountain_debuff(false, false, false, 0.0);
    }

    if (mountain.pixmap_item) {
        if (mountain.pixmap_item->scene()) {
            mountain.pixmap_item->scene()->removeItem(mountain.pixmap_item);
        }
        delete mountain.pixmap_item;
        mountain.pixmap_item = nullptr;
    }

    mountains_.remove(user);
}

void SkillManager::applyMountainEffect(player_entity* target) {
    if (!target || target->is_dead()) return;
    target->set_mountain_effect(true);
}

void SkillManager::removeMountainEffect(player_entity* target) {
    if (!target) return;
    target->set_mountain_effect(false);
}

// ==================== 辅助函数 ====================

player_entity* SkillManager::getOpponent(player_entity* user) {
    if (!player_manager_ || !user) return nullptr;

    player_entity* p1 = player_manager_->player1();
    player_entity* p2 = player_manager_->player2();

    if (p1 && p1 != user) return p1;
    if (p2 && p2 != user) return p2;
    return nullptr;
}

bool SkillManager::canFoxShadowDash(player_entity* user) const {
    if (!user || user->get_character_id() != 0) return false;

    auto it = fox_shadow_dash_states_.find(user);
    if (it == fox_shadow_dash_states_.end()) return false;

    const FoxShadowDashState& state = it.value();
    return state.can_shadow_dash &&
           state.shadow_dash_timer > 0.0 &&
           !state.is_fading;
}