//
// Created by shenlehan233 on 25-10-24.
//

#ifndef CHARACTER_H
#define CHARACTER_H

#include <QString>
#include <QColor>

class Character {
public:
    struct Stats {
        qreal width;
        qreal height;
        qreal maxSpeed;
        qreal acceleration;
        qreal jumpVelocity;
        int maxHealth;
        int attackDamage;
        qreal attackWidth;
        qreal attackHeight;
        qreal attackDuration;
        qreal attackCooldown;

        // 防御属性
        qreal defendDamageReduction;      // 防御伤害减免比例
        qreal defendMoveSpeedFactor;      // 防御时移动速度因子

        // 冲刺属性
        qreal dashDuration;               // 冲刺持续时间
        qreal dashCooldown;               // 冲刺冷却时间
        qreal dashDistance;               // 冲刺距离

        // 技能属性
        qreal skillDuration;              // 技能持续时间
        qreal skillCooldown;              // 技能冷却时间

        // 精力属性
        int maxEnergy;                    // 最大精力值
        int attackEnergyCost;             // 攻击精力消耗
        int dashEnergyCost;               // 冲刺精力消耗
        int skillEnergyCost;              // 技能精力消耗
        qreal defendEnergyCostFactor;     // 防御精力消耗因子
        qreal energyRecoveryRate;         // 精力恢复速度
    };

    Character(int id, const QString& name, const QColor& color, const Stats& stats);

    // Getters
    int getId() const { return id_; }
    QString getName() const { return name_; }
    QColor getColor() const { return color_; }
    Stats getStats() const { return stats_; }

    static Character getDefaultCharacter();
    static Character getCharacterById(int id);

    // 角色通用常量
    static constexpr qreal HIT_STUN_DURATION = 0.2;        // 受击硬直时间
    static constexpr qreal ENERGY_RECOVERY_DELAY = 3.0;    // 精力耗尽惩罚
    static constexpr int MAX_JUMPS = 2;                    // 最大跳跃次数
    static constexpr qreal ANIM_INTERVAL = 0.048;           // 每帧时长

private:
    int id_;
    QString name_;
    QColor color_;
    Stats stats_;
};

#endif