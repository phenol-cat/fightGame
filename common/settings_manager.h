#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <QColor>
#include <QSize>
#include <QMap>
#include <QString>

class ConfigManager {
public:
    static ConfigManager& getInstance();

    // UI相关配置（保留）
    QSize getButtonSize() const;
    QColor getButtonColor() const;
    QColor getButtonHoverColor() const;
    QColor getTextColor() const;

private:
    ConfigManager() = default;
};

#endif