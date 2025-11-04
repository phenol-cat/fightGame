//
// Created by shu18 on 25-10-19.
//

#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QColor>
#include "character.h"
#include "game_constants.h"

class player : public QGraphicsRectItem {
public:
    // 预定义颜色选项
    enum class player_color {
        blue = 0,
        red = 1,
        green = 2,
        yellow = 3,
        purple = 4,
        orange = 5
    };

    player(qreal x, qreal y, int characterId, QGraphicsItem *parent = nullptr);

    QRectF get_next_entity_rect(qreal new_x, qreal new_y) const;

    // 应用水平加速度
    void accelerate_x(qreal acc);

    // 应用垂直加速度，用于跳跃和重力
    void accelerate_y(qreal acc);

    // 物理更新函数，在游戏循环中调用
    void update_physics(qreal delta_time);

    // 通用移动函数
    void move_left();
    void move_right();
    void move_up();
    void move_down();

    // 获取颜色
    static QColor get_color_by_type(player_color color_type);

    // 攻击系统
    void attack();
    void take_damage(int damage);
    bool is_attacking() const { return is_attacking_; }
    void update_attack(qreal delta_time);
    void set_attack_key(bool pressed); // 统一攻击方法

    // 冲刺系统
    void dash();
    bool is_dashing() const { return is_dashing_; }
    void update_dash(qreal delta_time);
    void set_dash_key(bool pressed);

    // 防御系统
    void set_defend(bool defending);
    bool is_defending() const { return is_defending_; }

    // 攻击伤害值获取
    int get_attack_damage() const { return attack_damage_; }

    // 攻击冷却时间获取
    qreal get_attack_cooldown() const { return attack_cooldown_timer_; }

    // 获取下落触发状态，供碰撞检测使用
    bool get_trigger_drop() const { return trigger_drop_; }

    // 重置下落触发状态（在物理更新结束时调用）
    void reset_drop_trigger() { trigger_drop_ = false; }

    // 生命值系统
    int get_health() const { return health_; }
    int get_max_health() const { return max_health_; }
    bool is_dead() const { return health_ <= 0; }
    bool is_in_hit_stun() const { return hit_stun_timer_ > 0.0; }

    void respawn();
    void set_initial_position(qreal x, qreal y) {
        initial_x_ = x;
        initial_y_ = y;
    }

    // 设置朝向
    void set_facing(bool facing_right) { facing_right_ = facing_right; }
    // 获取朝向
    bool is_facing_right() const { return facing_right_; }

    // 碰撞框设置和获取
    void set_collision_rect(const QRectF& rect);
    QRectF get_collision_rect() const;

    // 角色相关
    int get_character_id() const { return character_.getId(); }
    QString get_character_name() const { return character_.getName(); }
    Character::Stats get_stats() const { return character_.getStats(); }

protected:
    bool is_on_ground = false;
    Character character_;
    int jumps_available = 2;
    const int max_jumps = 2;

    // 追踪输入状态
    bool is_jump_key_held = false;
    bool jump_key_was_held_last_frame = false;

    // 物理属性
    qreal velocity_x = 0.0;
    qreal velocity_y = 0.0;
    qreal acceleration_x = 0.0;
    qreal acceleration_y = 0.0;

    // 攻击属性
    bool is_attacking_ = false;
    qreal attack_timer_ = 0.0;
    qreal attack_cooldown_timer_ = 0.0;
    int attack_damage_ = 10;
    bool facing_right_ = true;

    // 冲刺属性
    bool is_dashing_ = false;
    qreal dash_timer_ = 0.0;
    qreal dash_cooldown_timer_ = 0.0;
    const qreal DASH_DURATION = 0.1;      // 冲刺持续时间
    const qreal DASH_COOLDOWN = 1.0;       // 冲刺冷却时间
    const qreal DASH_DISTANCE = 200.0;     // 冲刺距离

    // 防御属性
    bool is_defending_ = false;
    const qreal DEFEND_DAMAGE_REDUCTION = 0.2;   // 伤害减免
    const qreal DEFEND_MOVE_SPEED_FACTOR = 0.1;  // 防御时移动速度因子
    qreal air_time_ = 0.0;                       // 离开地面的时间
    const qreal DEFEND_AIR_ALLOWANCE = 0.1;      // 允许空中防御的时间窗口

    // 受击硬直
    qreal hit_stun_timer_ = 0.0;
    const qreal HIT_STUN_DURATION = 0.2;   // 受击硬直时间

    // 下落瞬时标志
    bool trigger_drop_ = false;

    // 生命值属性
    int health_ = 1000;
    int max_health_ = 1000;

    // 初始位置
    qreal initial_x_ = 0.0;
    qreal initial_y_ = 0.0;

    // 碰撞框
    QRectF collision_rect_;

private:
    void init_player();
    void update_defend_color(); // 更新防御状态颜色

    // 碰撞检测辅助方法
    bool check_vertical_collision(qreal new_y, qreal& corrected_y) const;
    bool check_horizontal_collision(qreal new_x, qreal& corrected_x) const;

    // 防御状态颜色相关
    QColor original_color_;           // 原始颜色
    QColor defend_color_ = Qt::gray;  // 防御状态颜色
    bool color_changed_ = false;      // 标记颜色是否已改变
};

#endif // PLAYER_H