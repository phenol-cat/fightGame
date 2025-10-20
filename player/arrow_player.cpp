//
// Created by shu18 on 25-10-19.
//

#include "arrow_player.h"
#include <QKeyEvent>

arrow_player::arrow_player(qreal x, qreal y, player_color color, QGraphicsItem *parent)
    : player(x, y, color, parent) {
}

void arrow_player::set_attack_key(bool pressed) {
    if (pressed) {
        attack();
    }
}
