//
// Created by 22232 on 2025/11/9.
//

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

    void setHealth(int value);
    void setEnergy(int value);
    void setTargetHealth(int value);
    void setTargetEnergy(int value);

    QProgressBar* healthBar() const { return health_bar_; }
    QProgressBar* energyBar() const { return energy_bar_; }

    // 添加获取反转状态的方法
    bool isInverted() const { return inverted_; }

    void updateHealthBarStyle(const QString& style_sheet);
    void updateEnergyBarStyle(const QString& style_sheet);

private:
    QProgressBar *health_bar_;
    QProgressBar *energy_bar_;
    QPropertyAnimation *health_animation_;
    QPropertyAnimation *energy_animation_;
    int target_health_;
    int target_energy_;
    bool inverted_;
};

#endif