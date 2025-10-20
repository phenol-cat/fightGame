//
// Created by shu18 on 25-10-19.
//

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QKeyEvent>
#include "../player/wasd_player.h"
#include "../player/arrow_player.h"

//这是主窗口类，切换视图在这里
class main_window : public QMainWindow {
    Q_OBJECT

private slots:
    void game_loop(); // 游戏主循环

public:
    main_window(QWidget *parent = nullptr);

    ~main_window();

    void keyPressEvent(QKeyEvent *event) override;

    void keyReleaseEvent(QKeyEvent *event) override; //重载键盘事件，按下和松开

    QGraphicsView *graphics_view;
    QGraphicsScene *game_scene; //进行游戏的场景
    QGraphicsScene *start_scene; //开始游戏之前的场景

    wasd_player *player_1;
    arrow_player *player_2;

    QTimer *game_timer;

    // 用于跟踪按下的键
    QSet<int> pressed_keys;

    void init_scene();

    void update_camera();

    void init_view();

    void add_test_items();

    void process_player_movement(); // 处理玩家移动

    void focusInEvent(QFocusEvent *event) override;

    void focusOutEvent(QFocusEvent *event) override;
};

#endif // MAINWINDOW_H
