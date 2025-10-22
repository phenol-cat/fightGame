#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <QColor>
#include <QSize>
#include <QMap>
#include <QString>

class ConfigManager {
public:
    static ConfigManager& getInstance();

    QSize getButtonSize() const;
    
    QColor getButtonColor() const;
    QColor getButtonHoverColor() const;
    QColor getTextColor() const;
    
    qreal getPlayerMaxSpeed() const;
    qreal getPlayerFriction() const;
    qreal getPlayerJumpVelocity() const;
    qreal getGravity() const;
    qreal getPlayerAcceleration() const;
    
    qreal getAttackWidth() const;
    qreal getAttackHeight() const;
    qreal getAttackDuration() const;
    qreal getAttackCooldown() const;
    int getAttackDamage() const;
    
    int getMaxHealth() const;

private:
    ConfigManager() = default;
};

#endif // CONFIG_MANAGER_H