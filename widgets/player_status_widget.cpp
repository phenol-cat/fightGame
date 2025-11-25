//
// Created by 22232 on 2025/11/9.
//

#include "player_status_widget.h"
#include "../common/game_config.h"

HealthEnergyWidget::HealthEnergyWidget(bool inverted, QWidget *parent)
    : QWidget(parent), inverted_(inverted), target_health_(100), target_energy_(100), target_cooldown_(100)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0); //

    // 创建血条
    health_bar_ = new QProgressBar();
    health_bar_->setRange(0, 100);
    health_bar_->setValue(100);
    health_bar_->setFixedSize(GameConstants::STATUS_WIDGET_WIDTH, GameConstants::HEALTH_BAR_HEIGHT);
    health_bar_->setTextVisible(false);
    health_bar_->setInvertedAppearance(inverted);

    // 创建精力条
    energy_bar_ = new QProgressBar();
    energy_bar_->setRange(0, 100);
    energy_bar_->setValue(100);
    energy_bar_->setFixedSize(GameConstants::STATUS_WIDGET_WIDTH, GameConstants::ENERGY_BAR_HEIGHT);
    energy_bar_->setTextVisible(false);
    energy_bar_->setInvertedAppearance(inverted);

    // 创建技能冷却条
    cooldown_bar_ = new QProgressBar();
    cooldown_bar_->setRange(0, 100);
    cooldown_bar_->setValue(100);
    cooldown_bar_->setFixedSize(GameConstants::STATUS_WIDGET_WIDTH, GameConstants::COOLDOWN_BAR_HEIGHT);
    cooldown_bar_->setTextVisible(false);
    cooldown_bar_->setInvertedAppearance(inverted);

    // 添加到布局
    layout->addWidget(health_bar_);
    layout->addWidget(energy_bar_);
    layout->addWidget(cooldown_bar_);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignTop);

    // 初始化动画
    health_animation_ = new QPropertyAnimation(health_bar_, "value", this);
    health_animation_->setDuration(200);
    health_animation_->setEasingCurve(QEasingCurve::OutCubic);

    energy_animation_ = new QPropertyAnimation(energy_bar_, "value", this);
    energy_animation_->setDuration(200);
    energy_animation_->setEasingCurve(QEasingCurve::OutCubic);

    cooldown_animation_ = new QPropertyAnimation(cooldown_bar_, "value", this);
    cooldown_animation_->setDuration(200);
    cooldown_animation_->setEasingCurve(QEasingCurve::OutCubic);
}

void HealthEnergyWidget::setHealth(int value)
{
    health_bar_->setValue(value);
}

void HealthEnergyWidget::setEnergy(int value)
{
    energy_bar_->setValue(value);
}

void HealthEnergyWidget::setTargetHealth(int value)
{
    if (value != target_health_) {
        target_health_ = value;

        if (health_animation_->state() == QPropertyAnimation::Running) {
            health_animation_->stop();
        }

        health_animation_->setStartValue(health_bar_->value());
        health_animation_->setEndValue(target_health_);
        health_animation_->start();
    }
}

void HealthEnergyWidget::setTargetEnergy(int value)
{
    if (value != target_energy_) {
        target_energy_ = value;

        if (energy_animation_->state() == QPropertyAnimation::Running) {
            energy_animation_->stop();
        }

        energy_animation_->setStartValue(energy_bar_->value());
        energy_animation_->setEndValue(target_energy_);
        energy_animation_->start();
    }
}

void HealthEnergyWidget::updateHealthBarStyle(const QString& style_sheet)
{
    health_bar_->setStyleSheet(style_sheet);
}

void HealthEnergyWidget::updateEnergyBarStyle(const QString& style_sheet)
{
    energy_bar_->setStyleSheet(style_sheet);
}

void HealthEnergyWidget::setCooldown(int value)
{
    cooldown_bar_->setValue(value);
}

void HealthEnergyWidget::setTargetCooldown(int value)
{
    if (value != target_cooldown_) {
        target_cooldown_ = value;

        if (cooldown_animation_->state() == QPropertyAnimation::Running) {
            cooldown_animation_->stop();
        }

        cooldown_animation_->setStartValue(cooldown_bar_->value());
        cooldown_animation_->setEndValue(target_cooldown_);
        cooldown_animation_->start();
    }
}

void HealthEnergyWidget::updateCooldownBarStyle(const QString& style_sheet)
{
    cooldown_bar_->setStyleSheet(style_sheet);
}