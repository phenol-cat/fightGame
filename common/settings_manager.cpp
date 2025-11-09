#include "settings_manager.h"

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

// UI相关配置实现（保留）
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