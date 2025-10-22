//
// Created by shu18 on 25-10-19.
//

#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QColor>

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

    // 物理常量 - 统一使用秒为单位
    static constexpr qreal MAX_SPEED = 300.0;
    static constexpr qreal FRICTION_FORCE = 300.0;
    static constexpr qreal JUMP_VELOCITY = -500.0;
    static constexpr qreal GRAVITY = 1000.0;
    static constexpr qreal PLAYER_ACCEL = 2400.0;
    static constexpr qreal ATTACK_WIDTH = 60.0;
    static constexpr qreal ATTACK_HEIGHT = 30.0;
    static constexpr qreal ATTACK_DURATION = 0.3;
    static constexpr qreal ATTACK_COOLDOWN = 0.5;
    static constexpr int ATTACK_DAMAGE = 10;
    static constexpr int MAX_HEALTH = 1000;

    player(qreal x, qreal y, player_color color, QGraphicsItem *parent = nullptr);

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
    QRectF get_attack_hitbox() const;
    void update_attack(qreal delta_time); // 使用精确的delta_time
    void set_attack_key(bool pressed); // 新增统一攻击方法

    // 攻击伤害值获取
    int get_attack_damage() const { return attack_damage_; }

    // 攻击冷却时间获取
    qreal get_attack_cooldown() const { return attack_cooldown_timer_; }

    // 生命值系统
    int get_health() const { return health_; }
    int get_max_health() const { return max_health_; }
    bool is_dead() const { return health_ <= 0; }

    void respawn();
    void set_initial_position(qreal x, qreal y) {
        initial_x_ = x;
        initial_y_ = y;
    }

    // 获取朝向
    bool is_facing_right() const { return facing_right_; }
    
    // 碰撞框设置和获取
    void set_collision_rect(const QRectF& rect);
    QRectF get_collision_rect() const;

protected:
    bool is_on_ground = false;
    player_color current_color;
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
    const int attack_damage_ = ATTACK_DAMAGE;
    bool facing_right_ = true;

    // 生命值属性
    int health_ = MAX_HEALTH;
    const int max_health_ = MAX_HEALTH;

    // 初始位置
    qreal initial_x_ = 0.0;
    qreal initial_y_ = 0.0;
    
    // 碰撞框
    QRectF collision_rect_;

private:
    void init_player(player_color color_type);

    // 碰撞检测辅助方法
    bool check_vertical_collision(qreal new_y, qreal& corrected_y) const;
    bool check_horizontal_collision(qreal new_x, qreal& corrected_x) const;
};

#endif // PLAYER_H