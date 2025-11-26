#ifndef PLAYER_H
#define PLAYER_H

#include <QKeyEvent>
#include <QGraphicsPixmapItem>
#include <QVector>
#include <QPixmap>
#include "character_definition.h"
#include "../common/game_config.h"
#include "bullet_entity.h"
#include <QTimer>
#include <QObject>

class BulletEntity;

class player_entity : public QObject , public QGraphicsRectItem {
    Q_OBJECT

public:
    // 枚举类型定义
    enum class AnimKind {
        None, Run, Idle, Defend, Air1, Air2, Air3, Air4, Air5, Hit,
        Skill, Skill_run, Skill_idle, Skill_defend, Skill_air1, Skill_air2, Skill_air3, Skill_air4, Skill_air5
    };
    enum class AnimState {
        None, Run, Idle, Defend, Air1, Air2, Air3, Air4, Air5, Hit,
        Skill, Skill_run, Skill_idle, Skill_defend, Skill_air1, Skill_air2, Skill_air3, Skill_air4, Skill_air5
    };

    // 构造函数
    player_entity(qreal x, qreal y, int characterId, QGraphicsItem *parent = nullptr);

    // 基本信息获取
    int get_character_id() const { return character_.getId(); }
    QString get_character_name() const { return character_.getName(); }
    Character::Stats get_stats() const { return character_.getStats(); }
    qreal get_width() const { return character_.getStats().width; }
    qreal get_height() const { return character_.getStats().height; }

    // 生命值系统
    int get_health() const { return health_; }
    int get_max_health() const { return max_health_; }
    bool is_dead() const { return health_ <= 0; }
    void take_damage(int damage);
    void respawn();

    // 精力值系统
    int get_energy() const { return static_cast<int>(energy_); }
    int get_max_energy() const { return static_cast<int>(max_energy_); }
    bool has_enough_energy(int cost) const { return energy_ >= static_cast<float>(cost); }
    void consume_energy(int amount);
    void update_energy(qreal delta_time);

    // 移动控制系统
    void move_left();
    void move_right();
    void move_up();
    void move_down();
    void accelerate_x(qreal acc);
    void accelerate_y(qreal acc);
    void set_v_x(qreal v_x);
    void set_v_y(qreal v_y);
    void set_acc_x(qreal acc_x);

    // 战斗系统
    void attack();
    void dash();
    void use_skill();
    void set_defend(bool defending);
    void set_invincible(bool invincible);
    void strengthen();
    void gain_energy();
    bool is_attacking() const { return is_attacking_; }
    bool is_dashing() const { return is_dashing_; }
    bool is_using_skill() const{ return using_skill;}
    bool is_defending() const { return is_defending_; }
    bool is_in_hit_stun() const { return hit_stun_timer_ > 0.0; }
    bool is_invincible() const { return is_invincible_ ;}
    bool is_locked() const{ return skill_locked_;}
    bool is_strengthened() const{ return strengthened;}

    // 攻击伤害判定
    bool can_deal_damage_this_attack() const;
    void mark_damage_dealt_this_attack();
    int get_attack_damage() const { return attack_damage_; }
    bool can_deal_damage_this_skill() const;
    void mark_damage_dealt_this_skill();

    //子弹相关
    void shootBullet();
    QVector<BulletEntity*> getActiveBullets() const { return active_bullets_; }

    // 新增：获取攻击特效帧（用于分身）
    QVector<QPixmap> getAttackFxFrames() const { return frames_attack_fx_; }

    // 物理和状态更新
    void update_physics(qreal delta_time);
    QRectF get_next_entity_rect(qreal new_x, qreal new_y) const;

    // 碰撞系统
    void set_collision_rect(const QRectF& rect);
    QRectF get_collision_rect() const;
    bool get_trigger_drop() const { return trigger_drop_; }
    void reset_drop_trigger() { trigger_drop_ = false; }

    // 动画和外观
    void load_sprite_sequence(const QStringList &idle, const QStringList &run, const QStringList &attack);
    void load_air_frames(const QString& air1Dir, const QString& air2Dir, const QString& air3Dir, const QString& air4Dir, const QString& air5Dir);
    // 加载攻击特效序列（用于代替攻击框）
    void load_attack_fx_sequence(const QStringList &fxFrames);
    void load_defend_frame(const QString& defendFramePath);
    // 添加强化动画加载方法
    void load_skill_use_frames(const QStringList &skillFrames);
    void start_skill_use_animation();
    void update_skill_use_animation(qreal delta_time);
    void load_skill_animations(const QStringList &skillIdle,
                              const QStringList &skillRun,
                              const QStringList &skillAttack);
    void load_skill_air_frames(const QString& skillAir1Dir,
                              const QString& skillAir2Dir,
                              const QString& skillAir3Dir,
                              const QString& skillAir4Dir,
                              const QString& skillAir5Dir);
    void load_skill_defend_frame(const QString& skillDefendFramePath);
    // 加载受击动画序列
    void load_hit_frames(const QStringList &hitFrames);
    void load_skill_hit_frames(const QStringList &skillHitFrames);
    // 输入处理
    void set_attack_key(bool pressed);
    void set_dash_key(bool pressed);
    void set_skill_key(bool pressed);
    void set_facing(bool facing_right) { facing_right_ = facing_right; }
    bool is_facing_right() const { return facing_right_; }
    qreal get_v_x() const { return velocity_x; }
    qreal get_v_y() const { return velocity_y; }

    // 初始位置设置
    void set_initial_position(qreal x, qreal y) {
        initial_x_ = x;
        initial_y_ = y;
    }

    enum class FadeState {
        None,
        FadeOut,  // 淡出
        FadeIn    // 淡入
    };

    // 透明度设置
    void setOpacity(qreal opacity) {
        if (sprite_item_) {
            sprite_item_->setOpacity(opacity);
        }
        // 如果有攻击特效，也设置透明度
        if (attack_sprite_item_) {
            attack_sprite_item_->setOpacity(opacity);
        }
    }

    // 获取当前透明度状态
    FadeState getFadeState() const { return fade_state_; }
    void setFadeState(FadeState state) { fade_state_ = state; }

    // 冷却时间获取
    qreal get_attack_cooldown() const { return attack_cooldown_timer_; }
    qreal get_skill_cooldown() const { return skill_cooldown_timer; }

    // 禁用/恢复攻击和精力恢复
    void disable_attack(qreal duration);
    void disable_energy_recovery(qreal duration);
    void restore_all_abilities();

    // 状态查询
    bool is_attack_disabled() const { return is_attack_disabled_; }
    bool is_energy_recovery_disabled() const { return is_energy_recovery_disabled_; }

    // 分身同步
    QPixmap getCurrentSpriteFrame() const {
        if (sprite_item_ && sprite_item_->pixmap().isNull() == false) {
            return sprite_item_->pixmap();
        }
        return QPixmap();
    }

    void set_mountain_effect(bool effected);
    bool is_mountain_effected() const { return mountain_effected_; }

    // 获取当前动画状态
    AnimState getCurrentAnimState() const { return last_anim_state_; }

    // 碰撞检测
    bool check_vertical_collision(qreal new_y, qreal& corrected_y) const;
    bool check_horizontal_collision(qreal new_x, qreal& corrected_x) const;

    // 大山debuff相关方法
    void set_mountain_debuff(bool slow, bool no_jump, bool no_dash, qreal duration);
    bool has_mountain_debuff() const {return mountain_debuff_slow_ || mountain_debuff_no_jump_ || mountain_debuff_no_dash_;}
    void update_mountain_debuff(qreal delta_time);

    // 蓄力状态
    bool is_charging() const { return is_charging_; }
    qreal get_strengthen_timer() const { return strengthen_timer_; }
    void start_charging();
    void update_charging(qreal delta_time);
    QPointF calculate_charging_bullet_position();
    void release_charged_attack();
    void release_charged_attack(bool is_force_release);
    void cancel_charging();
    bool is_charging_bullet_active() const {return is_charging_ && charging_bullet_ != nullptr;}

signals:
    void bulletFired(BulletEntity* bullet);

protected:
    // 物理状态
    bool is_on_ground = false;
    int jumps_available = 0;
    qreal velocity_x = 0.0;
    qreal velocity_y = 0.0;
    qreal acceleration_x = 0.0;
    qreal acceleration_y = 0.0;

private slots :
    void handleBulletExpired(BulletEntity* bullet);
    void handleBulletHit(player_entity* target, int damage);
    void handleBulletExploded(const QPointF& position);

private:
    // 初始化
    void init_player();
    void update_defend_color();

    // 状态更新
    void update_attack(qreal delta_time);
    void update_dash(qreal delta_time);
    void update_skill(qreal delta_time);
    void update_animation(qreal delta_time);
    void update_hit_animation(qreal delta_time);
    void start_hit_animation();

    // 动画辅助
    QPointF attack_fx_local_pos() const;

    // 添加淡入淡出状态
    FadeState fade_state_ = FadeState::None;

    // 核心数据
    Character character_;
    QRectF collision_rect_;
    qreal initial_x_ = 0.0;
    qreal initial_y_ = 0.0;

    // 战斗状态
    bool is_attacking_ = false;
    bool is_dashing_ = false;
    bool is_defending_ = false;
    bool using_skill = false;
    bool facing_right_ = true;
    bool has_dealt_damage_this_attack_ = false;
    bool is_invincible_ = false;
    bool has_dealt_damage_this_skill_ = false;
    bool skill_locked_ = false;
    bool strengthened = false;

    // 计时器
    qreal attack_timer_ = 0.0;
    qreal attack_cooldown_timer_ = 0.0;
    qreal dash_timer_ = 0.0;
    qreal dash_cooldown_timer_ = 0.0;
    qreal skill_timer = 0.0;
    qreal skill_cooldown_timer = 0.0;
    qreal hit_stun_timer_ = 0.0;
    qreal air_time_ = 0.0;
    qreal attack_body_anim_time_ = 0.0;
    qreal body_attack_frame_duration_ = 0.0;
    qreal fx_attack_frame_duration_ = 0.0;
    qreal strengthen_timer_ = 0.0;

    // 生命值和精力
    int health_ = 1000;
    int max_health_ = 1000;
    int attack_damage_ = 10;
    float energy_ = 100.0f;
    float max_energy_ = 100.0f;
    float energy_recovery_rate_ = 25.0f;
    float energy_accumulator_ = 0.0f;

    // 精力恢复系统
    bool can_recover_energy_ = true;
    qreal energy_recovery_delay_timer_ = 0.0;

    // 技能相关状态
    bool is_attack_disabled_ = false;
    bool is_energy_recovery_disabled_ = false;
    qreal attack_disable_timer_ = 0.0;
    qreal energy_recovery_disable_timer_ = 0.0;
    int attack_energy_ = 0;

    //子弹管理
    QVector<BulletEntity*> active_bullets_;
    void cleanupBullets();

    // 输入状态
    bool is_jump_key_held = false;
    bool jump_key_was_held_last_frame = false;
    bool trigger_drop_ = false;

    // 外观和动画
    bool color_changed_ = false;

    // 角色主身精灵，负责Idle、Run、Jump等常规动画
    QGraphicsPixmapItem* sprite_item_ = nullptr;
    // 攻击特效精灵，专门显示攻击动作，与主身分离
    QGraphicsPixmapItem* attack_sprite_item_ = nullptr;

    // 动画帧
    QVector<QPixmap> frames_idle_;
    QVector<QPixmap> frames_run_;
    QVector<QPixmap> frames_attack_;
    QVector<QPixmap> frames_idle_fx_;
    QVector<QPixmap> frames_attack_fx_;   // 攻击特效序列帧
    QPixmap frame_defend_;
    QPixmap frame_air1_;
    QPixmap frame_air2_;
    QPixmap frame_air3_;
    QPixmap frame_air4_;
    QPixmap frame_air5_;
    // 添加强化动画帧存储
    QVector<QPixmap> frames_skill_idle_;
    QVector<QPixmap> frames_skill_run_;
    QVector<QPixmap> frames_skill_attack_;
    QPixmap frame_skill_defend_;
    QPixmap frame_skill_air1_;
    QPixmap frame_skill_air2_;
    QPixmap frame_skill_air3_;
    QPixmap frame_skill_air4_;
    QPixmap frame_skill_air5_;
    // 受击动画帧
    QVector<QPixmap> frames_hit_;
    QVector<QPixmap> frames_skill_hit_;

    // 独立的攻击动画计时器
    qreal body_attack_anim_timer_ = 0.0;
    qreal fx_attack_anim_timer_ = 0.0;
    int body_attack_anim_index_ = 0;
    int fx_attack_anim_index_ = 0;

    // 受击动画计时器
    qreal hit_anim_timer_ = 0.0;
    int hit_anim_index_ = 0;
    qreal hit_frame_duration_ = 0.0;
    bool is_hit_anim_playing_ = false;

    // 分别的动画持续时间
    qreal body_attack_duration_ = 0.0;
    qreal fx_attack_duration_ = 0.0;

    bool mountain_effected_ = false;

    // 大山debuff状态
    bool mountain_debuff_slow_ = false;
    bool mountain_debuff_no_jump_ = false;
    bool mountain_debuff_no_dash_ = false;
    qreal mountain_debuff_timer_ = 0.0;

    // 保存原始移动速度，用于debuff恢复
    qreal original_max_speed_ = 0.0;

    // 动画状态
    int anim_index_ = 0;
    qreal anim_timer_ = 0.0;
    AnimState last_anim_state_ = AnimState::None;

    // 蓄力相关状态
    BulletEntity* charging_bullet_ = nullptr;
    bool is_charging_ = false;
    qreal charge_timer_ = 0.0;
    qreal max_charge_time_ = 10.0;

    // 强制释放后的冷却时间
    bool force_release_cooldown_ = false;
    qreal force_release_cooldown_timer_ = 0.0;
    static constexpr qreal FORCE_RELEASE_COOLDOWN = 0.3;

    // 蓄力攻击参数
    QSize min_bullet_size_ = QSize(20, 20);
    QSize max_bullet_size_ = QSize(500, 500);
    int min_charge_damage_ = 0;
    int max_charge_damage_ = 1000;
    float charge_energy_cost_rate_ = 20.0f;

    QVector<QPixmap> frames_skill_use_;
    bool is_skill_use_anim_playing_ = false;
    qreal skill_use_anim_timer_ = 0.0;
    int skill_use_anim_index_ = 0;
    qreal skill_use_frame_duration_ = 0.0;
};

#endif