//
// Created by shu18 on 25-10-19.
//
#ifndef WASD_PLAYER_H
#define WASD_PLAYER_H

#include "player.h"

class wasd_player : public player {
public:
    wasd_player(qreal x, qreal y, player_color color, QGraphicsItem *parent = nullptr);

    void set_attack_key(bool pressed);

private:
    bool w_pressed = false;
    bool a_pressed = false;
    bool s_pressed = false;
    bool d_pressed = false;
};

#endif // WASD_PLAYER_H
