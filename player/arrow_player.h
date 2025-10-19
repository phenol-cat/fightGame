//
// Created by shu18 on 25-10-19.
//

#ifndef ARROW_PLAYER_H
#define ARROW_PLAYER_H

#include "player.h"

class arrow_player : public player
{
public:
    arrow_player(qreal x, qreal y, player_color color, QGraphicsItem* parent = nullptr);


private:
    bool up_pressed = false;
    bool left_pressed = false;
    bool down_pressed = false;
    bool right_pressed = false;
};

#endif // ARROW_PLAYER_H