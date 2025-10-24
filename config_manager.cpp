#include "config_manager.h"

// Get config manager singleton instance
ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

// Get button size
QSize ConfigManager::getButtonSize() const {
    return QSize(200, 60);
}

// Get button colors
QColor ConfigManager::getButtonColor() const {
    return QColor(70, 130, 180);
}

QColor ConfigManager::getButtonHoverColor() const {
    return QColor(100, 160, 210);
}

QColor ConfigManager::getTextColor() const {
    return Qt::white;
}

// Get game configuration parameters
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

// Get attack configuration parameters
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

// Get health configuration parameters
int ConfigManager::getMaxHealth() const {
    return 1000;
}