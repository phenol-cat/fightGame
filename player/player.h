//
// Created by shu18 on 25-10-19.
//
#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QColor>

class player : public QGraphicsRectItem
{
public:
    // 预定义颜色选项
    enum class player_color {
        blue = 0,
        red = 1,
        green = 2,
        yellow = 3,
        purple = 4,
        orange = 5
    };

    player(qreal x, qreal y, player_color color, QGraphicsItem* parent = nullptr);


    // 通用移动函数
    void move_left();
    void move_right();
    void move_up();
    void move_down();

    // 获取颜色
    static QColor get_color_by_type(player_color color_type);

protected:
    qreal move_speed = 10.0;
    player_color current_color;

private:
    void init_player(player_color color_type);
};

#endif // PLAYER_H