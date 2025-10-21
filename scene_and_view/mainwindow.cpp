//
// Created by shu18 on 25-10-19.
//

#include "mainwindow.h"
#include "platform.h"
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

    // === 修改：初始化开始场景 ===
    start_scene_ = new start_scene(this);

    // 连接开始场景的信号
    connect(start_scene_, &start_scene::start_game, this, &main_window::switch_to_game_scene);
    connect(start_scene_, &start_scene::exit_game, this, &main_window::exit_application);

    // 默认显示开始场景
    graphics_view->setScene(start_scene_);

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
    //game_timer->start(16); // 约60FPS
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

void main_window::process_player_movement() {
    // 处理玩家1的移动（WASD）
    if (player_1 && !player_1->is_dead()) {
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
        // === 玩家1攻击（J键）===
        if (player1_attack_pressed) {
            player_1->set_attack_key(true);
        }
    }

    // 处理玩家2的移动（方向键）
    if (player_2 && !player_2->is_dead()) {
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
        // === 玩家2攻击（小键盘0）===
        if (player2_attack_pressed) {
            player_2->set_attack_key(true);
        }
    }
}

// === 绘制调试攻击框 ===
void main_window::draw_debug_attack_hitboxes() {
    // 移除上一帧的调试图形（避免重复绘制）
    QList<QGraphicsItem *> items = game_scene->items();
    for (QGraphicsItem *item: items) {
        if (item->data(0).toString() == "debug_attack_hitbox") {
            game_scene->removeItem(item);
            delete item;
        }
    }

    // 绘制玩家1的攻击框（红色半透明）
    if (player_1 && player_1->is_attacking()) {
        QRectF hitbox = player_1->get_attack_hitbox();
        QGraphicsRectItem *debug_rect = new QGraphicsRectItem(hitbox);
        debug_rect->setPen(QPen(Qt::red, 2)); // 红色边框
        debug_rect->setBrush(QBrush(QColor(255, 0, 0, 50))); // 半透明红色填充
        debug_rect->setData(0, "debug_attack_hitbox"); // 标记为调试图形
        game_scene->addItem(debug_rect);
    }

    // 绘制玩家2的攻击框（黄色半透明）
    if (player_2 && player_2->is_attacking()) {
        QRectF hitbox = player_2->get_attack_hitbox();
        QGraphicsRectItem *debug_rect = new QGraphicsRectItem(hitbox);
        debug_rect->setPen(QPen(Qt::yellow, 2)); // 黄色边框
        debug_rect->setBrush(QBrush(QColor(255, 255, 0, 50))); // 半透明黄色填充
        debug_rect->setData(0, "debug_attack_hitbox");
        game_scene->addItem(debug_rect);
    }
}

// === 攻击碰撞检测函数 ===
void main_window::check_attack_collisions() {
    if (!player_1 || !player_2) return;

    // 检查玩家1是否攻击到玩家2（玩家2必须存活）
    if (player_1->is_attacking() && !player_2->is_dead()) {
        QRectF attack_hitbox = player_1->get_attack_hitbox();
        QRectF player2_rect = player_2->boundingRect();
        QRectF player2_scene_rect = player_2->mapToScene(player2_rect).boundingRect();

        if (attack_hitbox.intersects(player2_scene_rect)) {
            player_2->take_damage(player_1->get_attack_damage());
            //qDebug() << "玩家1击中玩家2！造成" << player_1->get_attack_damage() << "点伤害";
        }
    }

    // 检查玩家2是否攻击到玩家1（玩家1必须存活）
    if (player_2->is_attacking() && !player_1->is_dead()) {
        QRectF attack_hitbox = player_2->get_attack_hitbox();
        QRectF player1_rect = player_1->boundingRect();
        QRectF player1_scene_rect = player_1->mapToScene(player1_rect).boundingRect();

        if (attack_hitbox.intersects(player1_scene_rect)) {
            player_1->take_damage(player_2->get_attack_damage());
            //qDebug() << "玩家2击中玩家1！造成" << player_2->get_attack_damage() << "点伤害";
        }
    }
}

// === 初始化生命值条 ===
void main_window::init_health_bars() {
    const qreal health_bar_width = 200.0;
    const qreal health_bar_height = 20.0;
    const qreal margin = 20.0;

    // 玩家1生命值条（左上角）
    health_bg_1 = new QGraphicsRectItem(0, 0, health_bar_width, health_bar_height);
    health_bg_1->setPos(margin, margin);
    health_bg_1->setBrush(QBrush(Qt::gray));
    health_bg_1->setPen(QPen(Qt::darkGray, 1));
    health_bg_1->setZValue(100); // 确保显示在最前面

    health_bar_1 = new QGraphicsRectItem(0, 0, health_bar_width, health_bar_height);
    health_bar_1->setPos(margin, margin);
    health_bar_1->setBrush(QBrush(Qt::green));
    health_bar_1->setPen(QPen(Qt::darkRed, 1));
    health_bar_1->setZValue(101);

    // 玩家2生命值条（右上角）
    qreal scene_width = game_scene->sceneRect().width();
    health_bg_2 = new QGraphicsRectItem(0, 0, health_bar_width, health_bar_height);
    health_bg_2->setPos(scene_width - health_bar_width - margin, margin);
    health_bg_2->setBrush(QBrush(Qt::gray));
    health_bg_2->setPen(QPen(Qt::darkGray, 1));
    health_bg_2->setZValue(100);

    health_bar_2 = new QGraphicsRectItem(0, 0, health_bar_width, health_bar_height);
    health_bar_2->setPos(scene_width - health_bar_width - margin, margin);
    health_bar_2->setBrush(QBrush(Qt::green));
    health_bar_2->setPen(QPen(Qt::darkRed, 1));
    health_bar_2->setZValue(101);

    // 添加到场景
    game_scene->addItem(health_bg_1);
    game_scene->addItem(health_bar_1);
    game_scene->addItem(health_bg_2);
    game_scene->addItem(health_bar_2);
}

// === 更新生命值条 ===
void main_window::update_health_bars() {
    if (!player_1 || !player_2) return;

    const qreal health_bar_width = 200.0;

    // 更新玩家1生命值条
    float health_percent_1 = static_cast<float>(player_1->get_health()) / player_1->get_max_health();
    health_percent_1 = qMax(0.0f, health_percent_1); // 确保不小于0

    qreal new_width_1 = health_bar_width * health_percent_1;
    health_bar_1->setRect(0, 0, new_width_1, 20);

    // 更新玩家2生命值条
    float health_percent_2 = static_cast<float>(player_2->get_health()) / player_2->get_max_health();
    health_percent_2 = qMax(0.0f, health_percent_2);

    qreal new_width_2 = health_bar_width * health_percent_2;
    health_bar_2->setRect(0, 0, new_width_2, 20);

    // 可选：根据血量改变颜色（血量低时变黄）
    if (health_percent_1 < 0.3) {
        health_bar_1->setBrush(QBrush(QColor(255, 165, 0))); // 橙色
    } else {
        health_bar_1->setBrush(QBrush(Qt::green));
    }

    if (health_percent_2 < 0.3) {
        health_bar_2->setBrush(QBrush(QColor(255, 165, 0))); // 橙色
    } else {
        health_bar_2->setBrush(QBrush(Qt::green));
    }
}

// === 检查玩家复活 ===
void main_window::check_player_respawn() {
    if (!auto_respawn_) return;

    const qreal DELTA_TIME = 0.016;

    // 检查玩家1复活
    if (player_1 && player_1->is_dead()) {
        respawn_timer_1_ += DELTA_TIME;
        if (respawn_timer_1_ >= respawn_delay_) {
            player_1->respawn();
            respawn_timer_1_ = 0.0;
        }
    } else {
        respawn_timer_1_ = 0.0;
    }

    // 检查玩家2复活
    if (player_2 && player_2->is_dead()) {
        respawn_timer_2_ += DELTA_TIME;
        if (respawn_timer_2_ >= respawn_delay_) {
            player_2->respawn();
            respawn_timer_2_ = 0.0;
        }
    } else {
        respawn_timer_2_ = 0.0;
    }
}

// ===切换到游戏场景 ===
void main_window::switch_to_game_scene() {
    static bool game_initialized = false; // 静态变量确保只初始化一次
    // 确保游戏场景已初始化
    if (!player_1) {
        player_1 = new wasd_player(200, 100, player::player_color::blue);
        game_scene->addItem(player_1);
    }
    if (!player_2) {
        player_2 = new arrow_player(950, 100, player::player_color::red);
        game_scene->addItem(player_2);
    }
    // === 修改：只在第一次切换时初始化场景元素 ===
    if (!game_initialized) {
        // 添加平台
        qreal scene_width = 1200.0;
        qreal platform_width = 300.0;
        qreal platform_x = (scene_width / 2.0) - (platform_width / 2.0);
        qreal platform_y = 400.0;

        Platform *floating_platform = new Platform(
            platform_x, platform_y, platform_width, 20, Platform::TerrainType::OneWayPlatform
        );

        const qreal GROUND_Y_TOP = 600.0;
        const qreal GROUND_HEIGHT = 100.0;
        Platform *main_ground = new Platform(
            0, GROUND_Y_TOP, 1200, GROUND_HEIGHT, Platform::TerrainType::Ground
        );

        const qreal SCENE_WIDTH = 1200.0;
        const qreal SCENE_HEIGHT = 700.0;
        const qreal WALL_THICKNESS = 20.0;
        Platform *left_wall = new Platform(0, 0, WALL_THICKNESS, SCENE_HEIGHT, Platform::TerrainType::Wall);
        Platform *right_wall = new Platform(SCENE_WIDTH - WALL_THICKNESS, 0, WALL_THICKNESS, SCENE_HEIGHT,
                                            Platform::TerrainType::Wall);

        game_scene->addItem(main_ground);
        game_scene->addItem(left_wall);
        game_scene->addItem(right_wall);
        game_scene->addItem(floating_platform);

        // 初始化生命值条
        init_health_bars();

        game_initialized = true;
    }

    // 切换到游戏场景
    graphics_view->setScene(game_scene);

    // 启动游戏循环
    game_timer->start(16);

    setFocus();
}

// ===切换到开始场景 ===
void main_window::switch_to_start_scene() {
    if (game_timer && game_timer->isActive()) {
        game_timer->stop();
    }
    graphics_view->setScene(start_scene_);
    setFocus();
}

// === 退出应用 ===
void main_window::exit_application() {
    QApplication::quit();
}


void main_window::keyPressEvent(QKeyEvent *event) {
    // 只处理我们关心的键
    int key = event->key();

    // === ESC键返回开始菜单 ===
    if (key == Qt::Key_Escape) {
        switch_to_start_scene();
        event->accept();
        return;
    }

    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right) {
        pressed_keys.insert(key);
        event->accept(); // 标记为已处理
    }
    // === 攻击按键 ===
    else if (key == Qt::Key_J) {
        // 玩家1攻击键（J）
        player1_attack_pressed = true;
        event->accept();
    } else if (key == Qt::Key_0) {
        // 玩家2攻击键（小键盘0）
        player2_attack_pressed = true;
        event->accept();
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
    }
    // ===攻击按键释放 ===
    else if (key == Qt::Key_J) {
        player1_attack_pressed = false;
        event->accept();
    } else if (key == Qt::Key_0) {
        player2_attack_pressed = false;
        event->accept();
    } else {
        QMainWindow::keyReleaseEvent(event);
    }
}


void main_window::game_loop() {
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

    // === 攻击碰撞检测 ===
    check_attack_collisions();


    // === 更新生命值条 ===
    update_health_bars();

    // === 检查玩家复活 ===
    check_player_respawn();

    // === 绘制调试攻击框 ===
    draw_debug_attack_hitboxes();

    update_camera();
    // 3. 渲染
    game_scene->update();
}
