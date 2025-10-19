//
// Created by shu18 on 25-10-19.
//

#include "mainwindow.h"
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QPen>
#include<QTimer>

main_window::main_window(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("游戏名");
    setFixedSize(1440, 900);

    init_scene();
    init_view();

    player_1 = new wasd_player(200, 550, player::player_color::blue);
    player_2 = new arrow_player(950, 550, player::player_color::red);

    game_scene->addItem(player_1);
    game_scene->addItem(player_2);

    // 设置焦点策略
    setFocusPolicy(Qt::StrongFocus);
    graphics_view->setFocusPolicy(Qt::NoFocus); // 重要：让视图不获取焦点
    setFocus(); // 设置焦点到主窗口

    // 安装事件过滤器
    qApp->installEventFilter(this);
    graphics_view->installEventFilter(this); // 也为视图安装事件过滤器

    // 创建游戏定时器
    game_timer = new QTimer(this);
    connect(game_timer, &QTimer::timeout, this, &main_window::game_loop);
    game_timer->start(16); // 约60FPS
}

main_window::~main_window() {
    if (game_timer) {
        game_timer->stop();
    }
}


// 添加焦点事件处理
void main_window::focusInEvent(QFocusEvent *event) {
    QMainWindow::focusInEvent(event);
    setFocus(); // 重新获取焦点
    //qDebug() << "窗口获得焦点";
}

void main_window::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    // qDebug() << "窗口失去焦点";
    // 可选：清空按键状态，避免按键"卡住"
    pressed_keys.clear();
}

void main_window::init_scene() {
    game_scene = new QGraphicsScene(this);
    game_scene->setSceneRect(0, 0, 1200, 700);
    game_scene->setBackgroundBrush(Qt::black);
}

void main_window::init_view() {
    graphics_view = new QGraphicsView(game_scene, this);
    graphics_view->setRenderHint(QPainter::Antialiasing);
    graphics_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    graphics_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    setCentralWidget(graphics_view);
    graphics_view->setAlignment(Qt::AlignCenter);
}

void main_window::keyPressEvent(QKeyEvent *event) {
    // 只处理我们关心的键
    int key = event->key();
    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right) {
        pressed_keys.insert(key);
        event->accept(); // 标记为已处理
    } else {
        QMainWindow::keyPressEvent(event);
    }
}

void main_window::keyReleaseEvent(QKeyEvent *event) {
    int key = event->key();
    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right) {
        pressed_keys.remove(key);
        event->accept(); // 标记为已处理
    } else {
        QMainWindow::keyReleaseEvent(event);
    }
}

void main_window::game_loop() {
    // 每帧处理玩家移动
    process_player_movement();

    // 可选：更新场景
    game_scene->update();
}

void main_window::process_player_movement() {
    // 处理玩家1的移动（WASD）
    if (player_1) {
        if (pressed_keys.contains(Qt::Key_W)) {
            player_1->move_up();
        }
        if (pressed_keys.contains(Qt::Key_S)) {
            player_1->move_down();
        }
        if (pressed_keys.contains(Qt::Key_A)) {
            player_1->move_left();
        }
        if (pressed_keys.contains(Qt::Key_D)) {
            player_1->move_right();
        }
    }

    // 处理玩家2的移动（方向键）
    if (player_2) {
        if (pressed_keys.contains(Qt::Key_Up)) {
            player_2->move_up();
        }
        if (pressed_keys.contains(Qt::Key_Down)) {
            player_2->move_down();
        }
        if (pressed_keys.contains(Qt::Key_Left)) {
            player_2->move_left();
        }
        if (pressed_keys.contains(Qt::Key_Right)) {
            player_2->move_right();
        }
    }
}
