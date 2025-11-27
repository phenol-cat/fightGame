//
// Created by 30484 on 25-11-18.
//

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

    // 添加获取拥有者的方法
    player_entity* getOwner() const { return owner_; }

    void updatePosition();  // 移除参数，使用内部的owner_
    void updateAnimation(); // 移除参数，使用内部的owner_
    bool isActive() const { return is_active_; }
    void setActive(bool active) { is_active_ = active; }

    // 伤害检测
    void checkDamage(player_entity* target, int damage);
    QRectF getDamageArea() const;

    // 新增：分身攻击相关方法
    void startAttack();
    void updateAttack(qreal delta_time);
    bool isAttacking() const { return is_attacking_; }
    QRectF getAttackRange() const;

    // 新增：攻击特效相关方法
    void loadAttackFxFrames(const QVector<QPixmap>& frames);
    void setAttackFxSize(const QSize& size) { attack_fx_size_ = size; }

    void setHasDealtAttackDamage(bool dealt) { has_dealt_attack_damage_ = dealt; }
    bool hasDealtAttackDamage() const { return has_dealt_attack_damage_; }

private:
    player_entity* owner_;
    QPointF offset_;
    bool is_active_;
    qreal damage_timer_;
    static constexpr qreal DAMAGE_INTERVAL = 1;

    // 新增：分身自己的朝向状态
    bool clone_facing_right_ = true;

    // 分身攻击状态
    bool is_attacking_ = false;
    qreal attack_timer_ = 0.0;
    qreal attack_duration_ = 0.3; // 攻击持续时间
    bool has_dealt_attack_damage_ = false;  // 标记是否已造成攻击伤害

    // 新增：攻击特效相关成员
    QGraphicsPixmapItem* attack_fx_item_ = nullptr;
    QVector<QPixmap> attack_fx_frames_;
    qreal attack_fx_timer_ = 0.0;
    int attack_fx_index_ = 0;
    qreal attack_fx_frame_duration_ = 0.05; // 攻击特效每帧持续时间
    QSize attack_fx_size_ = QSize(80, 80); // 攻击特效尺寸

    // 新增：更新攻击特效位置
    void updateAttackFxPosition();
};

class SkillManager : public QObject {
    Q_OBJECT

public:
    explicit SkillManager(QObject *parent = nullptr);

    // 绘制技能范围
    QPainterPath drawSkillHitbox(player_entity* User);
    // 定义技能效果
    void skillEffect(player_entity* User, player_entity* target);
    //定义技能效果
    bool successfulRelease(player_entity* User , player_entity* target);
    //技能释放流程
    void checkSkill(player_entity* User , player_entity* target);

    // 重置技能效果标记（当技能结束时调用）
    void resetSkillEffect(player_entity* User);

    // 分身管理
    void createShadowClones(player_entity* user);
    void updateShadowClones(player_entity* user);
    void clearShadowClones(player_entity* user);
    void clearAllShadowClones();
    player_entity* getOpponent(player_entity* user);

    // 获取和设置技能持续时间
    qreal getSkillDuration() const { return skill_duration_; }
    void setSkillDuration(qreal duration) { skill_duration_ = duration; }

    // PlayerManager 设置方法
    void setPlayerManager(PlayerManager* manager) { player_manager_ = manager; }

    // 控制倒置相关方法
    bool isControlInverted(player_entity* target) const;

    // 持续伤害更新方法
    void updateContinuousEffects(qreal delta_time);

    // 藏狐瞬移方法
    void triggerFoxShadowDash(player_entity* user);

    // 检查藏狐是否可以使用瞬移
    bool canFoxShadowDash(player_entity* user) const {
        if (!user || user->get_character_id() != 0) return false;

        auto it = fox_shadow_dash_states_.find(user);
        if (it == fox_shadow_dash_states_.end()) return false;

        const FoxShadowDashState& state = it.value();
        return state.can_shadow_dash &&
               state.shadow_dash_timer > 0.0 &&
               !state.is_fading;  // 不在淡入淡出过程中
    }

signals:
    // 信号：更换背景图片
    void changeBackground(int backgroundId);
    // 信号：恢复背景图片
    void restoreBackground();
    // 信号：显示技能特效
    void showSkillEffect(int playerId, int skillType);
    // 信号：悬空平台变色
    void changePlatformColor(int playerId, const QColor& color);
    void restorePlatformColor();

private slots:
    // 清理各角色技能状态的函数
    void restoreFoxState();          // 藏狐嘤嘤
    void restoreSunflowerState();    // 向日葵女皇
    void restoreElegantState();      // 高雅人士
    void restoreDeerState();         // 择玉鹿
    void restoreSteelBodyState();    // 钢铁之躯

private:
    // 玩家技能状态结构
    struct PlayerSkillState {
        QVector<ShadowClone*> shadow_clones;
        qreal shadow_clone_timer = 0.0;
        bool shadow_clones_active = false;
        bool last_attack_state = false; // 新增：记录上一次攻击状态
    };

    // 新增：恢复计时器映射，按角色管理
    QMap<int, QTimer*> restore_timers_;

    // 控制倒置状态
    struct ControlInversionState {
        bool active = false;
        qreal timer = 0.0;
        player_entity* target = nullptr;
    };

    // 钢铁之躯冲撞伤害状态
    struct SteelBodyChargeState {
        bool active = false;
        qreal damage_timer = 0.0;
        qreal min_speed_for_damage = 600.0;
        bool has_speed_boost = false;
        static constexpr qreal DAMAGE_INTERVAL = 0.3;
        static constexpr qreal MAX_SPEED_LIMIT = 1000.0;
    };

    // 藏狐嘤嘤瞬移状态
    struct FoxShadowDashState {
        bool can_shadow_dash = false;
        qreal shadow_dash_timer = 0.0;
        qreal fade_timer = 0.0;      // 新增：淡入淡出计时器 - 确保这行存在！
        bool is_fading = false;       // 新增：是否正在淡入淡出

        static constexpr qreal SHADOW_DASH_DURATION = 0.3;
        static constexpr qreal COOLDOWN_DURATION = 2.0;      // 新增：冷却时间2秒
        static constexpr qreal FADE_DURATION = 0.15;         // 新增：淡入淡出时间
    };

    // 瞬移状态管理
    QMap<player_entity*, FoxShadowDashState> fox_shadow_dash_states_;

    // 瞬移相关方法
    void triggerFoxShadowDash(player_entity* user, player_entity* target);
    QPointF calculateDashPosition(player_entity* user, player_entity* target);
    bool isValidPosition(const QPointF& position) const;

    // 大山结构
    struct Mountain {
        QGraphicsPixmapItem* pixmap_item = nullptr;
        player_entity* target = nullptr;
        player_entity* owner = nullptr;
        qreal velocity_y = 0.0;
        qreal timer = 0.0;
        bool is_active = false;
        bool has_landed = false;

        // debuff相关
        bool debuff_applied = false;
        qreal debuff_timer = 0.0;

        // 新增：首次伤害标志
        bool first_damage_applied = false;

        static constexpr qreal DURATION = 10.0;
        static constexpr qreal GRAVITY = 2000.0;
        static constexpr qreal INITIAL_VELOCITY = 0.0;
        static constexpr qreal WIDTH = 600.0;
        static constexpr qreal HEIGHT = 450.0;
        static constexpr qreal MAX_VELOCITY = 1200.0; // 速度上限

        // debuff配置
        static constexpr qreal DEBUFF_DURATION = 0.5;       // debuff持续时间
        static constexpr qreal DEBUFF_INTERVAL = 0.5;       // debuff应用间隔
        static constexpr bool DEBUFF_SLOW = true;           // 是否减速
        static constexpr bool DEBUFF_NO_JUMP = true;        // 是否禁止跳跃
        static constexpr bool DEBUFF_NO_DASH = true;        // 是否禁止冲刺
    };

    // 存储技能持续时间
    qreal skill_duration_ = 5.0;
    // 存储被禁用的对手指针
    player_entity* disabled_opponent_ = nullptr;
    // 恢复计时器
    QTimer* restore_timer_;

    // 按玩家管理分身状态
    QMap<player_entity*, PlayerSkillState> player_skill_states_;
    qreal shadow_clone_duration_ = 10.0; // 分身持续时间

    // 控制倒置状态管理
    QMap<player_entity*, ControlInversionState> control_inversion_states_;

    // 钢铁之躯冲撞状态管理
    QMap<player_entity*, SteelBodyChargeState> steel_body_charge_states_;

    // 大山管理
    QMap<player_entity*, Mountain> mountains_;

    PlayerManager* player_manager_ = nullptr;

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

    // 追踪技能是否已经触发效果（防止重复触发）
    QSet<player_entity*> skill_effect_applied_;
};

#endif