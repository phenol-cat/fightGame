//
// Created by shenlehan233 on 25-10-24.
//

#ifndef CHARACTER_H
#define CHARACTER_H

#include <QString>
#include <QColor>

// Character class to encapsulate character properties and skills
class Character {
public:
    struct Stats {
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
    };

    Character(int id, const QString& name, const QColor& color, const Stats& stats);

    // Getters
    int getId() const { return id_; }
    QString getName() const { return name_; }
    QColor getColor() const { return color_; }
    Stats getStats() const { return stats_; }

    // Preset characters
    static Character getDefaultCharacter(); // Character 0 - default
    static Character getCharacterById(int id);

private:
    int id_;
    QString name_;
    QColor color_;
    Stats stats_;
};

#endif