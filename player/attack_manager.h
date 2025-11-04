#ifndef ATTACK_H
#define ATTACK_H
#include <QGraphicsScene>
#include <QList>
#include <QObject>
#include "player.h"

class attack_manager : public QObject{
public:
    explicit attack_manager(QObject *parent = nullptr);

private:
    // 检查单个攻击者对目标的碰撞
    void checkCollision(player *attacker, player *target);
};

#endif  // ATTACK_H
