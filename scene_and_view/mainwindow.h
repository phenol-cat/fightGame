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
#include "start_scene.h"
#include "QApplication"

//这是主窗口类，切换视图在这里
class main_window : public QMainWindow {
    Q_OBJECT

private slots:
    void game_loop(); // 游戏主循环
    void switch_to_game_scene(); // 切换到游戏场景
    void switch_to_start_scene(); // 切换到开始场景
    void exit_application(); // 退出应用

public:
    main_window(QWidget *parent = nullptr);

    ~main_window();

    void keyPressEvent(QKeyEvent *event) override;

    void keyReleaseEvent(QKeyEvent *event) override; //重载键盘事件，按下和松开

    QGraphicsView *graphics_view;
    QGraphicsScene *game_scene; //进行游戏的场景
    start_scene *start_scene_; //开始游戏之前的场景

    wasd_player *player_1;
    arrow_player *player_2;

    QTimer *game_timer;

    // 用于跟踪按下的键
    QSet<int> pressed_keys;

    // 攻击按键状态
    bool player1_attack_pressed = false;
    bool player2_attack_pressed = false; //默认player1用wsad，player2用箭头

    void init_scene();

    void update_camera();

    void init_view();


    void process_player_movement(); // 处理玩家移动

    void focusInEvent(QFocusEvent *event) override;

    void focusOutEvent(QFocusEvent *event) override;

    // === 调试攻击框函数 ===
    void draw_debug_attack_hitboxes();

    // === 攻击碰撞检测函数 ===
    void check_attack_collisions();

    // === 新增：生命值条相关 ===
    QGraphicsRectItem *health_bg_1 = nullptr; // 玩家1血条背景
    QGraphicsRectItem *health_bar_1 = nullptr; // 玩家1血条
    QGraphicsRectItem *health_bg_2 = nullptr; // 玩家2血条背景
    QGraphicsRectItem *health_bar_2 = nullptr; // 玩家2血条

    void init_health_bars(); // 初始化生命值条
    void update_health_bars(); // 更新生命值条显示

    // === 新增：复活相关 ===
    void check_player_respawn();

    bool auto_respawn_ = true; // 自动复活开关
    qreal respawn_timer_1_ = 0.0;
    qreal respawn_timer_2_ = 0.0;
    const qreal respawn_delay_ = 2.0; // 复活延迟时间（秒）
};

#endif // MAINWINDOW_H
