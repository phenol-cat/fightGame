#ifndef HEALTH_ENERGY_WIDGET_H
#define HEALTH_ENERGY_WIDGET_H

#include <QWidget>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QPropertyAnimation>

class HealthEnergyWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HealthEnergyWidget(bool inverted = false, QWidget *parent = nullptr);

    // 状态设置方法
    void setHealth(int value);
    void setEnergy(int value);
    void setCooldown(int value);
    void setTargetHealth(int value);
    void setTargetEnergy(int value);
    void setTargetCooldown(int value);

    // 组件访问方法
    QProgressBar* healthBar() const { return health_bar_; }
    QProgressBar* energyBar() const { return energy_bar_; }
    QProgressBar* cooldownBar() const { return cooldown_bar_; }

    // 状态查询方法
    bool isInverted() const { return inverted_; }

    // 样式更新方法
    void updateHealthBarStyle(const QString& style_sheet);
    void updateEnergyBarStyle(const QString& style_sheet);
    void updateCooldownBarStyle(const QString& style_sheet);

private:
    // 组件成员
    QProgressBar *health_bar_;
    QProgressBar *energy_bar_;
    QProgressBar *cooldown_bar_;

    // 动画成员
    QPropertyAnimation *health_animation_;
    QPropertyAnimation *energy_animation_;
    QPropertyAnimation *cooldown_animation_;

    // 状态成员
    int target_health_;
    int target_energy_;
    int target_cooldown_;
    bool inverted_;
};

#endif