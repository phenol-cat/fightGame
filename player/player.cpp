//
// Created by shu18 on 25-10-19.
//

#include "player.h"
#include <QBrush>
#include <QPen>
#include <QGraphicsScene>
player::player(qreal x, qreal y, player_color color, QGraphicsItem* parent)
    : QGraphicsRectItem(0, 0, 50, 50, parent), current_color(color)
{
    setPos(x, y);
    init_player(color);
}

void player::init_player(player_color color_type)
{
    QColor color = get_color_by_type(color_type);
    setBrush(QBrush(color));

    // 设置边框
    setPen(QPen(Qt::white, 2));
}

QColor player::get_color_by_type(player_color color_type)
{
    switch(color_type) {
        case player_color::blue:
            return QColor(65, 105, 225);    // 皇家蓝
        case player_color::red:
            return QColor(220, 20, 60);     // 深红
        case player_color::green:
            return QColor(34, 139, 34);     // 森林绿
        case player_color::yellow:
            return QColor(255, 215, 0);     // 金色
        case player_color::purple:
            return QColor(147, 112, 219);   // 中紫色
        case player_color::orange:
            return QColor(255, 140, 0);     // 深橙色
        default:
            return Qt::white;
    }
}

void player::move_left()
{
    setPos(x() - move_speed, y());
    // 强制场景更新
    if (scene()) {
        scene()->update();
    }
}

void player::move_right()
{
    setPos(x() + move_speed, y());
    if (scene()) {
        scene()->update();
    }
}

void player::move_up()
{
    setPos(x(), y() - move_speed);
    if (scene()) {
        scene()->update();
    }
}

void player::move_down()
{
    setPos(x(), y() + move_speed);
    if (scene()) {
        scene()->update();
    }
}