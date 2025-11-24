//
// Created by 30484 on 25-11-18.
//

#ifndef SKILL_MANAGER_H
#define SKILL_MANAGER_H
#include <QObject>
#include "../entities/player_entity.h"

//技能管理类
//管理技能效果，技能持续时间
class SkillManager : public QObject {
    Q_OBJECT

public:
    // 构造函数
    explicit SkillManager(QObject *parent = nullptr);

    //绘制技能范围
    QPainterPath drawSkillHitbox(player_entity* User);
    //定义技能效果
    void skillEffect(player_entity* User , player_entity* target);
    //判定技能是否命中
    bool successfulRelease(player_entity* User , player_entity* target);
    //技能释放流程
    void checkSkill(player_entity* User , player_entity* target);


};



#endif //SKILL_MANAGER_H
