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

    // 字体配置方法
    static QFont getTitleFont();
    static QFont getButtonFont();
    static QFont getLabelFont();
    static QFont getSmallFont();

    // 字体加载方法
    static void loadCustomFont();
    static QString getCustomFontFamily();

    // UI相关配置方法
    QSize getButtonSize() const;
    QColor getButtonColor() const;
    QColor getButtonHoverColor() const;
    QColor getTextColor() const;

private:
    ConfigManager() = default;
    static QString customFontFamily_;
    static bool fontLoaded_;
};

#endif