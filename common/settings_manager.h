#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <QColor>
#include <QSize>
#include <QMap>
#include <QString>
#include <QFont>

class ConfigManager {
public:
    static ConfigManager& getInstance();

    // UI相关配置（保留）
    QSize getButtonSize() const;
    QColor getButtonColor() const;
    QColor getButtonHoverColor() const;
    QColor getTextColor() const;

    // Font configuration
    static QFont getTitleFont();
    static QFont getButtonFont();
    static QFont getLabelFont();
    static QFont getSmallFont();

    // Load custom font
    static void loadCustomFont();
    static QString getCustomFontFamily();

private:
    ConfigManager() = default;
    static QString customFontFamily_;
    static bool fontLoaded_;
};

#endif