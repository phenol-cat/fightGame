#ifndef CHARACTER_H
#define CHARACTER_H

#include <QColor>

class Character {
public:
    // 角色属性结构体
    struct Stats {
        // 基本属性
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
        int jumpEnergyCost;               // 跳跃精力消耗
        int skillEnergyCost;              // 技能精力消耗
        qreal defendEnergyCostFactor;     // 防御精力消耗因子
        qreal energyRecoveryRate;         // 精力恢复速度
        qreal energyRecoveryDelay;        // 精力耗尽惩罚

        // 其他属性
        int maxJumps;                     // 最大跳跃次数
        qreal hitStunDuration;            // 受击硬直时间
        qreal animInterval;               // 每帧时长
    };

    // 构造函数
    Character(int id, const QString& name, const QColor& color, const Stats& stats);

    // 获取器
    int getId() const { return id_; }
    QString getName() const { return name_; }
    QColor getColor() const { return color_; }
    Stats getStats() const { return stats_; }

    // 静态方法
    static Character getDefaultCharacter();
    static Character getCharacterById(int id);

private:
    int id_;
    QString name_;
    QColor color_;
    Stats stats_;
};

#endif