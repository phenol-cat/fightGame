#include "settings_manager.h"
#include <QFontDatabase>
#include <QDebug>

// Initialize static members
QString ConfigManager::customFontFamily_ = "";
bool ConfigManager::fontLoaded_ = false;

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

void ConfigManager::loadCustomFont() {
    if (fontLoaded_) return;

    int fontId = QFontDatabase::addApplicationFont(":/fonts/zpix.ttf");
    if (fontId != -1) {
        QStringList fontFamilies = QFontDatabase::applicationFontFamilies(fontId);
        if (!fontFamilies.isEmpty()) {
            customFontFamily_ = fontFamilies.at(0);
            fontLoaded_ = true;
            qDebug() << "Custom font loaded successfully:" << customFontFamily_;
        } else {
            qDebug() << "Failed to load custom font families";
            customFontFamily_ = "Arial";  // Fallback
        }
    } else {
        qDebug() << "Failed to load custom font from resource";
        customFontFamily_ = "Arial";  // Fallback
    }
}

QString ConfigManager::getCustomFontFamily() {
    if (!fontLoaded_) {
        loadCustomFont();
    }
    return customFontFamily_;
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

// Font configuration - Minecraft-style custom zpix font
QFont ConfigManager::getTitleFont() {
    QString fontFamily = getCustomFontFamily();
    QFont font(fontFamily, 48, QFont::Normal);  // zpix is already bold/blocky style
    return font;
}

QFont ConfigManager::getButtonFont() {
    QString fontFamily = getCustomFontFamily();
    QFont font(fontFamily, 18, QFont::Normal);
    return font;
}

QFont ConfigManager::getLabelFont() {
    QString fontFamily = getCustomFontFamily();
    QFont font(fontFamily, 16, QFont::Normal);
    return font;
}

QFont ConfigManager::getSmallFont() {
    QString fontFamily = getCustomFontFamily();
    QFont font(fontFamily, 10, QFont::Normal);
    return font;
}