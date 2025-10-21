#include "mainwindow.h"
#include "platform.h"
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QPen>
#include <QTimer>
#include <QScreen>
#include <QProgressBar>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QApplication>

// 主窗口构造函数
main_window::main_window(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("平台对战游戏");

    // 设置窗口大小为屏幕的75%
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int windowWidth = screenGeometry.width() * 0.75;
    int windowHeight = screenGeometry.height() * 0.75;
    setFixedSize(windowWidth, windowHeight);

    // 初始化游戏场景和视图
    initialize_scene();
    initialize_view();

    // 初始化开始场景
    start_scene_ = new start_scene(this);

    // 连接开始场景的信号
    connect(start_scene_, &start_scene::start_game, this, &main_window::switch_to_game_scene);
    connect(start_scene_, &start_scene::exit_game, this, &main_window::exit_application);

    // 默认显示开始场景
    graphics_view_->setScene(start_scene_);

    // 设置焦点策略
    setFocusPolicy(Qt::StrongFocus);
    graphics_view_->setFocusPolicy(Qt::NoFocus);
    setFocus();

    // 创建游戏定时器（但不立即启动）
    game_timer_ = new QTimer(this);
    connect(game_timer_, &QTimer::timeout, this, &main_window::game_loop);

    // 创建玩家管理器
    player_manager_ = new PlayerManager(this);
}

// 主窗口析构函数
main_window::~main_window() {
    stop_game_loop();
}

// 切换到游戏场景
void main_window::switch_to_game_scene() {
    static bool game_initialized = false;

    if (!game_initialized) {
        initialize_game_environment();
        game_initialized = true;
    }

    show_game_scene();
    start_game_loop();
}

// 切换到开始场景
void main_window::switch_to_start_scene() {
    stop_game_loop();

    // 隐藏血条界面
    if (health_overlay_) {
        health_overlay_->hide();
    }

    graphics_view_->setScene(start_scene_);
    setFocus();
}

// 退出应用程序
void main_window::exit_application() {
    QApplication::quit();
}

// 初始化游戏场景
void main_window::initialize_scene() {
    game_scene_ = new QGraphicsScene(this);
    game_scene_->setSceneRect(0, 0, GameConstants::SCENE_WIDTH, GameConstants::SCENE_HEIGHT);
    game_scene_->setBackgroundBrush(Qt::black);
}

// 初始化图形视图
void main_window::initialize_view() {
    graphics_view_ = new QGraphicsView(game_scene_, this);
    graphics_view_->setRenderHint(QPainter::Antialiasing);
    graphics_view_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    graphics_view_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    graphics_view_->setAlignment(Qt::AlignCenter);
    setCentralWidget(graphics_view_);
}

// 初始化游戏环境
void main_window::initialize_game_environment() {
    player_manager_->initializePlayers(game_scene_);
    create_game_platforms();
    initialize_health_bars();
}

// 创建游戏平台
void main_window::create_game_platforms() {
    using namespace GameConstants;

    // 浮动平台
    Platform *floating_platform = new Platform(
        (SCENE_WIDTH - FLOATING_PLATFORM_WIDTH) / 2.0,
        FLOATING_PLATFORM_Y,
        FLOATING_PLATFORM_WIDTH,
        20.0,
        Platform::TerrainType::OneWayPlatform
    );

    // 主地面
    Platform *main_ground = new Platform(0, GROUND_Y_TOP, SCENE_WIDTH, GROUND_HEIGHT, Platform::TerrainType::Ground);

    // 墙壁
    Platform *left_wall = new Platform(0, 0, WALL_THICKNESS, SCENE_HEIGHT, Platform::TerrainType::Wall);
    Platform *right_wall = new Platform(SCENE_WIDTH - WALL_THICKNESS, 0, WALL_THICKNESS, SCENE_HEIGHT, Platform::TerrainType::Wall);

    add_platforms_to_scene({main_ground, left_wall, right_wall, floating_platform});
}

// 将平台添加到场景中
void main_window::add_platforms_to_scene(const QVector<Platform*> &platforms) {
    for (Platform *platform : platforms) {
        if (platform && game_scene_) {
            game_scene_->addItem(platform);
        }
    }
}

// 初始化血条界面
void main_window::initialize_health_bars() {
    health_overlay_ = new QWidget(this);
    health_overlay_->setAttribute(Qt::WA_TransparentForMouseEvents);
    health_overlay_->setStyleSheet("background: transparent;");

    // 创建布局
    QHBoxLayout *layout = new QHBoxLayout(health_overlay_);
    layout->setContentsMargins(GameConstants::HEALTH_BAR_MARGIN,
                              GameConstants::HEALTH_BAR_MARGIN,
                              GameConstants::HEALTH_BAR_MARGIN, 0);
    layout->setSpacing(0);

    // 玩家1血条
    health_bar_1_ = new QProgressBar();
    health_bar_1_->setRange(0, 100);
    health_bar_1_->setValue(100);
    health_bar_1_->setFixedSize(GameConstants::HEALTH_BAR_WIDTH, 20);
    health_bar_1_->setStyleSheet(create_health_bar_style(Qt::green));

    // 玩家2血条
    health_bar_2_ = new QProgressBar();
    health_bar_2_->setRange(0, 100);
    health_bar_2_->setValue(100);
    health_bar_2_->setFixedSize(GameConstants::HEALTH_BAR_WIDTH, 20);
    health_bar_2_->setStyleSheet(create_health_bar_style(Qt::green));

    layout->addWidget(health_bar_1_);
    layout->addStretch();
    layout->addWidget(health_bar_2_);

    health_overlay_->setGeometry(0, 0, width(), GameConstants::HEALTH_BAR_HEIGHT);
    health_overlay_->hide(); // 初始隐藏，进入游戏时显示
}

// 更新血条显示
void main_window::update_health_bars() {
    if (!player_manager_) return;

    update_single_health_bar(PlayerManager::PlayerId::Player1, health_bar_1_, Qt::green);
    update_single_health_bar(PlayerManager::PlayerId::Player2, health_bar_2_, Qt::green);
}

// 更新单个血条
void main_window::update_single_health_bar(PlayerManager::PlayerId player_id, QProgressBar *health_bar, const QColor &color) {
    if (!health_bar) return;

    player *player = player_manager_->getPlayer(player_id);
    if (!player) return;

    float health_percent = static_cast<float>(player->get_health()) / player->get_max_health();
    health_percent = qMax(0.0f, health_percent);
    health_bar->setValue(health_percent * 100);

    bool is_low_health = health_percent < 0.3f;
    health_bar->setStyleSheet(create_health_bar_style(color, is_low_health));
}

// 创建血条样式表
QString main_window::create_health_bar_style(const QColor& main_color, bool is_low_health) {
    const QColor chunk_color = is_low_health ? QColor(255, 165, 0) : main_color;
    QColor dark_color = chunk_color.darker(120);

    return QString(
        "QProgressBar {"
        "    border: 2px solid #333333;"
        "    border-radius: 5px;"
        "    background: #444444;"
        "    text-align: center;"
        "    color: white;"
        "    font-weight: bold;"
        "}"
        "QProgressBar::chunk {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 %1, stop:1 %2);"
        "    border-radius: 3px;"
        "}"
    ).arg(chunk_color.lighter(110).name(), dark_color.name());
}

// 键盘按下事件处理
void main_window::keyPressEvent(QKeyEvent *event) {
    int key = event->key();

    // ESC键返回开始菜单
    if (key == Qt::Key_Escape) {
        switch_to_start_scene();
        event->accept();
        return;
    }

    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right) {
        pressed_keys_.insert(key);
        event->accept();
    } else if (key == Qt::Key_J) {
        player1_attack_pressed_ = true;
        event->accept();
    } else if (key == Qt::Key_0) {
        player2_attack_pressed_ = true;
        event->accept();
    } else {
        QMainWindow::keyPressEvent(event);
    }
}

// 键盘释放事件处理
void main_window::keyReleaseEvent(QKeyEvent *event) {
    int key = event->key();
    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right) {
        pressed_keys_.remove(key);
        event->accept();
    } else if (key == Qt::Key_J) {
        player1_attack_pressed_ = false;
        event->accept();
    } else if (key == Qt::Key_0) {
        player2_attack_pressed_ = false;
        event->accept();
    } else {
        QMainWindow::keyReleaseEvent(event);
    }
}

// 处理玩家输入
void main_window::process_player_input() {
    if (!player_manager_) return;
    player_manager_->processInput(pressed_keys_, player1_attack_pressed_, player2_attack_pressed_);
}

// 更新摄像机视角
void main_window::update_camera() {
    if (!player_manager_ || !graphics_view_) return;

    player* player1 = player_manager_->player1();
    player* player2 = player_manager_->player2();

    if (!player1 || !player2) return;

    // 计算玩家边界
    qreal p1_x = player1->x() + player1->rect().width() / 2.0;
    qreal p2_x = player2->x() + player2->rect().width() / 2.0;
    qreal p1_y = player1->y() + player1->rect().height() / 2.0;
    qreal p2_y = player2->y() + player2->rect().height() / 2.0;

    qreal min_x = qMin(p1_x, p2_x);
    qreal max_x = qMax(p1_x, p2_x);
    qreal min_y = qMin(p1_y, p2_y);
    qreal max_y = qMax(p1_y, p2_y);

    // 计算缩放
    QSize view_size = graphics_view_->size();
    qreal required_width = (max_x - min_x) + GameConstants::CAMERA_MARGIN * 2;
    qreal required_height = (max_y - min_y) + GameConstants::CAMERA_MARGIN * 2;

    qreal scale_x = view_size.width() / required_width;
    qreal scale_y = view_size.height() / required_height;
    qreal target_scale = qMin(scale_x, scale_y);

    // 限制缩放范围
    QRectF scene_rect = game_scene_->sceneRect();
    qreal min_scale_x = view_size.width() / scene_rect.width() * 0.99;
    target_scale = qBound(min_scale_x, target_scale, GameConstants::MAX_CAMERA_SCALE);

    // 应用变换
    QTransform transform;
    transform.scale(target_scale, target_scale);
    graphics_view_->setTransform(transform);

    // 计算中心点
    qreal center_x = (p1_x + p2_x) / 2.0;
    qreal ideal_center_y = scene_rect.height() / 2.0;
    graphics_view_->centerOn(QPointF(center_x, ideal_center_y));
}

// 获得焦点事件处理
void main_window::focusInEvent(QFocusEvent *event) {
    QMainWindow::focusInEvent(event);
    setFocus();
}

// 失去焦点事件处理
void main_window::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    pressed_keys_.clear();
}

// 窗口大小改变事件处理
void main_window::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    if (health_overlay_) {
        health_overlay_->setGeometry(0, 0, width(), GameConstants::HEALTH_BAR_HEIGHT);
    }
}

// 检查攻击碰撞
void main_window::check_attack_collisions() {
    if (!player_manager_) return;

    auto check_collision = [](player *attacker, player *target) {
        if (!attacker || !target || !attacker->is_attacking() || target->is_dead()) {
            return;
        }

        QRectF attack_hitbox = attacker->get_attack_hitbox();
        QRectF target_rect = target->mapToScene(target->boundingRect()).boundingRect();

        if (attack_hitbox.intersects(target_rect)) {
            target->take_damage(attacker->get_attack_damage());
        }
    };

    check_collision(player_manager_->player1(), player_manager_->player2());
    check_collision(player_manager_->player2(), player_manager_->player1());
}

// 移除旧的调试项
void main_window::remove_old_debug_items() {
    if (!game_scene_) return;

    QList<QGraphicsItem *> debug_items;
    QList<QGraphicsItem *> items = game_scene_->items();

    for (QGraphicsItem *item : items) {
        if (item->data(0).toString() == "debug_attack_hitbox") {
            debug_items.append(item);
        }
    }

    for (QGraphicsItem *item : debug_items) {
        game_scene_->removeItem(item);
        delete item;  // 手动删除调试项
    }
}

// 绘制玩家攻击判定框
void main_window::draw_player_attack_hitbox(player *player) {
    if (!player || !player->is_attacking()) return;

    QRectF hitbox = player->get_attack_hitbox();
    QGraphicsRectItem *debug_rect = new QGraphicsRectItem(hitbox);
    debug_rect->setPen(QPen(Qt::yellow, 2));
    debug_rect->setBrush(QBrush(QColor(255, 255, 0, 50)));
    debug_rect->setData(0, "debug_attack_hitbox");

    // 添加到场景中，场景会管理其生命周期
    game_scene_->addItem(debug_rect);
}

// 绘制调试攻击判定框
void main_window::draw_debug_attack_hitboxes() {
    if (!game_scene_) return;

    remove_old_debug_items();
    draw_player_attack_hitbox(player_manager_->player1());
    draw_player_attack_hitbox(player_manager_->player2());
}

// 显示游戏场景
void main_window::show_game_scene() {
    graphics_view_->setScene(game_scene_);

    // 显示血条界面
    if (health_overlay_) {
        health_overlay_->show();
    }
}

// 启动游戏循环
void main_window::start_game_loop() {
    if (game_timer_ && !game_timer_->isActive()) {
        game_timer_->start(GameConstants::FRAME_RATE_MS);
    }
    setFocus();
}

// 停止游戏循环
void main_window::stop_game_loop() {
    if (game_timer_ && game_timer_->isActive()) {
        game_timer_->stop();
    }
}

// 游戏主循环
void main_window::game_loop() {
    const qreal DELTA_TIME = GameConstants::FRAME_RATE_MS / 1000.0;

    // 处理输入
    process_player_input();

    // 物理更新
    player_manager_->updatePhysics(DELTA_TIME);

    // 游戏逻辑
    check_attack_collisions();
    update_health_bars();
    player_manager_->checkRespawn(DELTA_TIME);
    draw_debug_attack_hitboxes();
    update_camera();

    // 渲染
    if (game_scene_) {
        game_scene_->update();
    }
}