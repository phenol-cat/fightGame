#include "settings_manager.h"

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

QSize ConfigManager::getButtonSize() const {
    return QSize(300, 60);
}

QColor ConfigManager::getButtonColor() const {
    return QColor(70, 130, 180);
}

QColor ConfigManager::getButtonHoverColor() const {
    return QColor(100, 160, 210);
}

QColor ConfigManager::getTextColor() const {
    return Qt::white;
}

qreal ConfigManager::getPlayerMaxSpeed() const {
    return 300.0;
}

qreal ConfigManager::getPlayerFriction() const {
    return 300.0;
}

qreal ConfigManager::getPlayerJumpVelocity() const {
    return -500.0;
}

qreal ConfigManager::getGravity() const {
    return 1000.0;
}

qreal ConfigManager::getPlayerAcceleration() const {
    return 2400.0;
}

qreal ConfigManager::getAttackWidth() const {
    return 60.0;
}

qreal ConfigManager::getAttackHeight() const {
    return 30.0;
}

qreal ConfigManager::getAttackDuration() const {
    return 0.3;
}

qreal ConfigManager::getAttackCooldown() const {
    return 0.5;
}

int ConfigManager::getAttackDamage() const {
    return 10;
}

int ConfigManager::getMaxHealth() const {
    return 1000;
}