#ifndef SKILL_MANAGER_H
#define SKILL_MANAGER_H

#include <QObject>
#include <QTimer>
#include <QSet>
#include <QGraphicsPixmapItem>
#include <QMap>
#include "player_system.h"
#include "../common/game_config.h"

// 分身类定义
class ShadowClone : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    explicit ShadowClone(player_entity* owner, const QPointF& offset, QGraphicsItem* parent = nullptr);
    virtual ~ShadowClone();

    // 基本功能
    player_entity* getOwner() const { return owner_; }
    bool isActive() const { return is_active_; }
    void setActive(bool active) { is_active_ = active; }

    // 位置和动画更新
    void updatePosition();
    void updateAnimation();

    // 伤害检测
    void checkDamage(player_entity* target, int damage);
    QRectF getDamageArea() const;

    // 攻击功能
    void startAttack();
    void updateAttack(qreal delta_time);
    bool isAttacking() const { return is_attacking_; }
    QRectF getAttackRange() const;

    // 攻击特效
    void loadAttackFxFrames(const QVector<QPixmap>& frames);
    void setAttackFxSize(const QSize& size) { attack_fx_size_ = size; }
    void setHasDealtAttackDamage(bool dealt) { has_dealt_attack_damage_ = dealt; }
    bool hasDealtAttackDamage() const { return has_dealt_attack_damage_; }

private:
    // 核心属性
    player_entity* owner_;
    QPointF offset_;
    bool is_active_;
    qreal damage_timer_;
    bool clone_facing_right_ = true;

    // 攻击相关
    bool is_attacking_ = false;
    qreal attack_timer_ = 0.0;
    qreal attack_duration_ = 0.3;
    bool has_dealt_attack_damage_ = false;

    // 特效相关
    QGraphicsPixmapItem* attack_fx_item_ = nullptr;
    QVector<QPixmap> attack_fx_frames_;
    qreal attack_fx_timer_ = 0.0;
    int attack_fx_index_ = 0;
    qreal attack_fx_frame_duration_ = 0.05;
    QSize attack_fx_size_ = QSize(80, 80);

    // 常量
    static constexpr qreal DAMAGE_INTERVAL = 1;

    void updateAttackFxPosition();
};

class SkillManager : public QObject {
    Q_OBJECT

public:
    // 结构体定义
    struct PlayerSkillState {
        QVector<ShadowClone*> shadow_clones;
        qreal shadow_clone_timer = 0.0;
        bool shadow_clones_active = false;
        bool last_attack_state = false;
    };

    struct ControlInversionState {
        bool active = false;
        qreal timer = 0.0;
        player_entity* target = nullptr;
    };

    struct SteelBodyChargeState {
        bool active = false;
        qreal damage_timer = 0.0;
        qreal min_speed_for_damage = 600.0;
        bool has_speed_boost = false;
        static constexpr qreal DAMAGE_INTERVAL = 0.3;
        static constexpr qreal MAX_SPEED_LIMIT = 1000.0;
    };

    struct FoxShadowDashState {
        bool can_shadow_dash = false;
        qreal shadow_dash_timer = 0.0;
        qreal fade_timer = 0.0;
        bool is_fading = false;
        static constexpr qreal SHADOW_DASH_DURATION = 0.3;
        static constexpr qreal COOLDOWN_DURATION = 2.0;
        static constexpr qreal FADE_DURATION = 0.15;
    };

    struct Mountain {
        QGraphicsPixmapItem* pixmap_item = nullptr;
        player_entity* target = nullptr;
        player_entity* owner = nullptr;
        qreal velocity_y = 0.0;
        qreal timer = 0.0;
        bool is_active = false;
        bool has_landed = false;
        bool debuff_applied = false;
        qreal debuff_timer = 0.0;
        bool first_damage_applied = false;

        static constexpr qreal DURATION = 10.0;
        static constexpr qreal GRAVITY = 2000.0;
        static constexpr qreal INITIAL_VELOCITY = 0.0;
        static constexpr qreal WIDTH = 600.0;
        static constexpr qreal HEIGHT = 450.0;
        static constexpr qreal MAX_VELOCITY = 1200.0;
        static constexpr qreal DEBUFF_DURATION = 0.5;
        static constexpr qreal DEBUFF_INTERVAL = 0.5;
        static constexpr bool DEBUFF_SLOW = true;
        static constexpr bool DEBUFF_NO_JUMP = true;
        static constexpr bool DEBUFF_NO_DASH = true;
    };

public:
    explicit SkillManager(QObject *parent = nullptr);

    // 核心技能功能
    QPainterPath drawSkillHitbox(player_entity* User);
    void skillEffect(player_entity* User, player_entity* target);
    bool successfulRelease(player_entity* User, player_entity* target);
    void checkSkill(player_entity* User, player_entity* target);
    void resetSkillEffect(player_entity* User);

    // 分身管理
    void createShadowClones(player_entity* user);
    void updateShadowClones(player_entity* user);
    void clearShadowClones(player_entity* user);
    void clearAllShadowClones();
    player_entity* getOpponent(player_entity* user);

    // 配置和工具函数
    qreal getSkillDuration() const { return skill_duration_; }
    void setSkillDuration(qreal duration) { skill_duration_ = duration; }
    void setPlayerManager(PlayerManager* manager) { player_manager_ = manager; }

    // 状态查询
    bool isControlInverted(player_entity* target) const;
    bool canFoxShadowDash(player_entity* user) const;

    // 更新函数
    void updateContinuousEffects(qreal delta_time);

    // 瞬移功能
    void triggerFoxShadowDash(player_entity* user);

    // 清理函数
    void clearAllSkills();
    void clearAllTimers();

signals:
    void changeBackground(int backgroundId);
    void restoreBackground();
    void showSkillEffect(int playerId, int skillType);
    void changePlatformColor(int playerId, const QColor& color);
    void restorePlatformColor();

private slots:
    void restoreFoxState();
    void restoreSunflowerState();
    void restoreElegantState();
    void restoreDeerState();
    void restoreSteelBodyState();

private:
    // 瞬移相关方法
    void triggerFoxShadowDash(player_entity* user, player_entity* target);
    QPointF calculateDashPosition(player_entity* user, player_entity* target);
    bool isValidPosition(const QPointF& position) const;

    // 控制倒置相关方法
    void applyControlInversion(player_entity* target);
    void removeControlInversion(player_entity* target);
    void updateControlInversion(qreal delta_time);

    // 钢铁之躯冲撞伤害检测
    void updateSteelBodyCharge(player_entity* user, player_entity* target, qreal delta_time);

    // 大山相关方法
    void createMountain(player_entity* user, player_entity* target);
    void updateMountain(player_entity* user, qreal delta_time);
    void removeMountain(player_entity* user);
    void applyMountainEffect(player_entity* target);
    void removeMountainEffect(player_entity* target);
    bool checkMountainGroundCollision(Mountain& mountain, const QRectF& mountain_rect, qreal previous_bottom);
    bool checkTargetOnGroundDetailed(player_entity* target, qreal proposed_y, qreal& corrected_y);

private:
    // 状态管理
    QMap<player_entity*, PlayerSkillState> player_skill_states_;
    QMap<player_entity*, ControlInversionState> control_inversion_states_;
    QMap<player_entity*, SteelBodyChargeState> steel_body_charge_states_;
    QMap<player_entity*, FoxShadowDashState> fox_shadow_dash_states_;
    QMap<player_entity*, Mountain> mountains_;
    QSet<player_entity*> skill_effect_applied_;

    // 配置和工具
    QMap<int, QTimer*> restore_timers_;
    PlayerManager* player_manager_ = nullptr;
    player_entity* disabled_opponent_ = nullptr;
    qreal skill_duration_ = 5.0;
    qreal shadow_clone_duration_ = 10.0;
    QTimer* restore_timer_;
};

#endif