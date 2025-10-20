//
// Created by shu18 on 25-10-19.
//

#include "wasd_player.h"
#include <QKeyEvent>

wasd_player::wasd_player(qreal x, qreal y, player_color color, QGraphicsItem *parent)
    : player(x, y, color, parent) {
}

void wasd_player::set_attack_key(bool pressed) {
    if (pressed) {
        attack();
    }
}
