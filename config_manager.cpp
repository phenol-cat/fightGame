#include "config_manager.h"
#include "player/player.h"

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

QSize ConfigManager::getButtonSize() const {
    return QSize(200, 60);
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
    return player::MAX_SPEED;
}

qreal ConfigManager::getPlayerFriction() const {
    return player::FRICTION_FORCE;
}

qreal ConfigManager::getPlayerJumpVelocity() const {
    return player::JUMP_VELOCITY;
}

qreal ConfigManager::getGravity() const {
    return player::GRAVITY;
}

qreal ConfigManager::getPlayerAcceleration() const {
    return player::PLAYER_ACCEL;
}

qreal ConfigManager::getAttackWidth() const {
    return player::ATTACK_WIDTH;
}

qreal ConfigManager::getAttackHeight() const {
    return player::ATTACK_HEIGHT;
}

qreal ConfigManager::getAttackDuration() const {
    return player::ATTACK_DURATION;
}

qreal ConfigManager::getAttackCooldown() const {
    return player::ATTACK_COOLDOWN;
}

int ConfigManager::getAttackDamage() const {
    return player::ATTACK_DAMAGE;
}

int ConfigManager::getMaxHealth() const {
    return player::MAX_HEALTH;
}