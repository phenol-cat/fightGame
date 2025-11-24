#include "settings_manager.h"

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

// UI相关配置实现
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

// Font configuration - Minecraft-style clear fonts for better Chinese display
QFont ConfigManager::getTitleFont() {
    QFont font("SimHei", 64, QFont::Bold);  // 黑体 - bold, blocky style
    font.setLetterSpacing(QFont::AbsoluteSpacing, 2);  // Slight spacing for readability
    return font;
}

QFont ConfigManager::getButtonFont() {
    QFont font("SimHei", 22, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 1);
    return font;
}

QFont ConfigManager::getLabelFont() {
    QFont font("SimHei", 20, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 1);
    return font;
}

QFont ConfigManager::getSmallFont() {
    QFont font("SimHei", 12, QFont::DemiBold);
    return font;
}