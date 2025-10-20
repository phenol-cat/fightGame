//
// Created by shu18 on 25-10-19.
//

#include "mainwindow.h"
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QPen>
#include<QTimer>
#include <QScreen>
main_window::main_window(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("游戏名");
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();

    // 2. 计算窗口尺寸：例如设置为屏幕宽度的 75% 和高度的 80%
    int windowWidth = screenGeometry.width() * 0.75;
    int windowHeight = screenGeometry.height() * 0.80;

    // 3. 设置固定尺寸
    setFixedSize(windowWidth, windowHeight);
    // ===============================================

    init_scene();
    init_view();

    player_1 = new wasd_player(200, 100, player::player_color::blue);
    player_2 = new arrow_player(950, 100, player::player_color::red);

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

void main_window::update_camera() {
    if (!player_1 || !player_2 || !graphics_view) {
        return;
    }

    // 1. 获取两个玩家的中心点坐标
    // QGraphicsItem::pos() 返回的是左上角坐标，需要加上半个宽度和半个高度
    qreal p1_x = player_1->x() + player_1->rect().width() / 2.0;
    qreal p2_x = player_2->x() + player_2->rect().width() / 2.0;
    qreal p1_y = player_1->y() + player_1->rect().height() / 2.0;
    qreal p2_y = player_2->y() + player_2->rect().height() / 2.0;

    // 2. 计算两个玩家的水平中点
    qreal center_x = (p1_x + p2_x) / 2.0;

    // 3. 计算两个玩家的垂直中点（通常只使用地面Y坐标，或者使用平均Y）
    // 为了简单起见，我们让摄像机保持在固定的垂直高度，或使用玩家的平均Y坐标。
    // 这里使用固定的垂直高度，让画面稳定，只进行水平平移
    // qreal center_y = (p1_y + p2_y) / 2.0;

    // 假设场景的理想垂直中心是 350 (场景高 700 / 2)
    qreal ideal_center_y = game_scene->sceneRect().height() / 2.0;

    QPointF center_point(center_x, ideal_center_y);

    // 4. 应用摄像机跟随
    // graphics_view::centerOn 会将视口的中心对准这个点
    graphics_view->centerOn(center_point);

    // 额外步骤：限制摄像机平移范围 (可选，但推荐)
    // 确保摄像机不会平移到场景的边界之外
    // 如果不限制，当玩家靠近边缘时，屏幕可能会看到黑色的场景背景。

    // [注意：如果您希望视图永远保持居中，并且场景大于视图，则不需要额外的限制。]
    // 简单限制：如果视图的宽度是 800，场景是 1200，那么中心点的 X 可以在 400 到 800 之间平移。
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

void main_window::game_loop(){
    // 1. 处理输入（Input -> Acceleration）
    //    现在这个函数不再直接移动玩家，而是根据按键设置玩家的加速度（acceleration_x / acceleration_y）。
    process_player_movement();

    // 2. 物理更新 (Acceleration -> Velocity -> Position) (新增核心步骤)
    //    这里的 1.0 是一个简化的时间步长（Delta Time）。
    //    理想情况下，你应该使用一个更精确的值，例如 QTimer::interval() / 1000.0。
    const qreal DELTA_TIME = 0.016;

    if (player_1) {
        player_1->update_physics(DELTA_TIME);
    }
    if (player_2) {
        player_2->update_physics(DELTA_TIME);
    }
    update_camera();
    // 3. 渲染
    game_scene->update();
}

void main_window::process_player_movement() {
    // 处理玩家1的移动（WASD）
    if (player_1) {
        // W 键现在应该调用跳跃逻辑
        if (pressed_keys.contains(Qt::Key_W)) {
            player_1->move_up(); // move_up() 现在应该实现跳跃逻辑（设置一个负的 velocity_y）
        }
        // A/D 键现在应该设置水平加速度
        if (pressed_keys.contains(Qt::Key_A)) {
            player_1->move_left(); // move_left() 现在应该设置 acceleration_x 为负值
        }
        if (pressed_keys.contains(Qt::Key_D)) {
            player_1->move_right(); // move_right() 现在应该设置 acceleration_x 为正值
        }
        // S 键（下蹲或特殊动作）
        // if (pressed_keys.contains(Qt::Key_S)) { player_1->move_down(); }
    }

    // 处理玩家2的移动（方向键）
    if (player_2) {
        // UP 键现在应该调用跳跃逻辑
        if (pressed_keys.contains(Qt::Key_Up)) {
            player_2->move_up();
        }
        // LEFT/RIGHT 键现在应该设置水平加速度
        if (pressed_keys.contains(Qt::Key_Left)) {
            player_2->move_left();
        }
        if (pressed_keys.contains(Qt::Key_Right)) {
            player_2->move_right();
        }
        // DOWN 键（下蹲或特殊动作）
        // if (pressed_keys.contains(Qt::Key_Down)) { player_2->move_down(); }
    }
}
