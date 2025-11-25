//
// Created by 30484 on 25-11-18.
//

#ifndef SKILL_MANAGER_H
#define SKILL_MANAGER_H

#include <QObject>
#include <QTimer>
#include <QSet>
#include "../entities/player_entity.h"

class SkillManager : public QObject {
    Q_OBJECT

public:
    explicit SkillManager(QObject *parent = nullptr);

    // 绘制技能范围
    QPainterPath drawSkillHitbox(player_entity* User);
    // 定义技能效果
    void skillEffect(player_entity* User, player_entity* target);
    //定义技能效果
    bool successfulRelease(player_entity* User , player_entity* target);
    //技能释放流程
    void checkSkill(player_entity* User , player_entity* target);

    // 重置技能效果标记（当技能结束时调用）
    void resetSkillEffect(player_entity* User);

    // 获取和设置技能持续时间
    qreal getSkillDuration() const { return skill_duration_; }
    void setSkillDuration(qreal duration) { skill_duration_ = duration; }

    signals:
    // 信号：更换背景图片
    void changeBackground(int backgroundId);
    // 信号：恢复背景图片
    void restoreBackground();
    // 信号：显示技能特效
    void showSkillEffect(int playerId, int skillType);
    // 信号：悬空平台变色
    void changePlatformColor(int playerId, const QColor& color);
    void restorePlatformColor();

private slots:
    // 恢复对手状态的槽函数
    void restoreOpponentState();

private:
    // 存储技能持续时间
    qreal skill_duration_ = 5.0;
    // 存储被禁用的对手指针
    player_entity* disabled_opponent_ = nullptr;
    // 恢复计时器
    QTimer* restore_timer_ = nullptr;
    // 追踪技能是否已经触发效果（防止重复触发）
    QSet<player_entity*> skill_effect_applied_;
};

#endif