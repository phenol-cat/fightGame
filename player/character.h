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
        qreal friction;
        qreal gravity;
        int maxHealth;
        int attackDamage;
        qreal attackWidth;
        qreal attackHeight;
        qreal attackDuration;
        qreal attackCooldown;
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

#endif // CHARACTER_H