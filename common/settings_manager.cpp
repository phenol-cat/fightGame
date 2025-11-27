#include "settings_manager.h"
#include <QFontDatabase>
#include <QDebug>

// 初始化静态成员
QString ConfigManager::customFontFamily_ = "";
bool ConfigManager::fontLoaded_ = false;

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

// 字体加载相关方法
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
            customFontFamily_ = "Arial";  // 备用字体
        }
    } else {
        qDebug() << "Failed to load custom font from resource";
        customFontFamily_ = "Arial";  // 备用字体
    }
}

QString ConfigManager::getCustomFontFamily() {
    if (!fontLoaded_) {
        loadCustomFont();
    }
    return customFontFamily_;
}

// 字体配置方法 - Minecraft风格的自定义zpix字体
QFont ConfigManager::getTitleFont() {
    QString fontFamily = getCustomFontFamily();
    QFont font(fontFamily, 48, QFont::Normal);  // zpix已经是粗体/方块风格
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