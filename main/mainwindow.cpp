#include "mainwindow.h"

#include <iostream>
#include <QApplication>
#include <QFile>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QPen>
#include <QProgressBar>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollBar>
#include <QTimer>
#include "../entities/platform_entity.h"
#include "../systems/combat_system.h"
#include "../common/debug_shape.h"

// ==================== 构造函数和析构函数 ====================
main_window::main_window(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("南苏争霸");
    setFixedSize(GameConstants::WINDOW_WIDTH, GameConstants::WINDOW_HEIGHT);

    health_overlay_ = nullptr;
    health_energy_1_ = nullptr;
    health_energy_2_ = nullptr;
    score_board = nullptr;
    winner_label_ = nullptr;
    pause_overlay_ = nullptr;
    return_to_menu_button_ = nullptr;

    initialize_scene();
    initialize_view();

    start_scene_ = new main_menu(this);
    settings_scene_ = new settings(this);
    character_select_scene_ = new character_selection(this);
    key_help_scene_ = new key_help_scene(this);

    // 先创建 player_manager_ 和 attack_manager_
    player_manager_ = new PlayerManager(this);
    attack_manager_ = new combat_system(this);

    // 然后创建 skill_manager_ 并设置 PlayerManager 引用
    skill_manager_ = new SkillManager(this);
    skill_manager_->setPlayerManager(player_manager_);

    // 连接 PlayerManager 和 SkillManager
    player_manager_->setSkillManager(skill_manager_);

    connect(skill_manager_, &SkillManager::changePlatformColor, this, &main_window::onChangePlatformColor);
    connect(skill_manager_, &SkillManager::restorePlatformColor, this, &main_window::onRestorePlatformColor);

    connect(skill_manager_, &SkillManager::changeBackground, this, &main_window::onChangeBackground);
    connect(skill_manager_, &SkillManager::restoreBackground, this, &main_window::onRestoreBackground);

    connect(start_scene_, &main_menu::start_game, this, &main_window::switch_to_character_select_scene);
    connect(start_scene_, &main_menu::exit_game, this, &main_window::exit_application);
    connect(start_scene_, &main_menu::settings_game, this, &main_window::switch_to_settings_scene);

    connect(settings_scene_, &settings::back_to_menu, this, &main_window::switch_to_start_scene);
    connect(settings_scene_, &settings::show_key_help, this, &main_window::switch_to_key_help_scene);
    connect(key_help_scene_, &key_help_scene::back_to_settings, this, &main_window::switch_to_settings_scene);

    connect(character_select_scene_, &character_selection::start_game, this, &main_window::switch_to_game_scene);
    connect(character_select_scene_, &character_selection::back_to_menu, this, &main_window::switch_to_start_scene);

    connect(settings_scene_, &settings::back_to_menu, this, &main_window::switch_to_start_scene);

    graphics_view_->setScene(start_scene_);

    setFocusPolicy(Qt::StrongFocus);
    graphics_view_->setFocusPolicy(Qt::NoFocus);
    setFocus();

    game_timer_ = new QTimer(this);
    connect(game_timer_, &QTimer::timeout, this, &main_window::game_loop);

    connect(player_manager_,&PlayerManager::update_score,this,&main_window::update_board);

    create_pause_overlay();
}

main_window::~main_window() {
    stop_game_loop();

    // 断开所有信号槽连接
    if (skill_manager_) {
        disconnect(skill_manager_, nullptr, this, nullptr);
        skill_manager_->clearAllSkills(); // 添加这行
    }
    if (game_timer_) {
        disconnect(game_timer_, nullptr, this, nullptr);
    }

    // 清理UI组件
    if (health_overlay_) {
        delete health_overlay_;
        health_overlay_ = nullptr;
    }
    if (pause_overlay_) {
        delete pause_overlay_;
        pause_overlay_ = nullptr;
    }
}

// ==================== 初始化系统 ====================
void main_window::initialize_scene() {
    game_scene_ = new QGraphicsScene(this);
    game_scene_->setSceneRect(0, 0, GameConstants::SCENE_WIDTH, GameConstants::SCENE_HEIGHT);

    QPixmap bg(":/backgrounds/0.png");
    if (!bg.isNull()) {
        // 直接缩放图片到场景大小（16:9）
        bg = bg.scaled(GameConstants::SCENE_WIDTH, GameConstants::SCENE_HEIGHT,
                      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

        background_item_ = game_scene_->addPixmap(bg);
        background_item_->setPos(0, 0);
        background_item_->setZValue(-1000);
        background_item_->setData(0, "background");
    } else {
        // 回退到纯色背景
        game_scene_->setBackgroundBrush(Qt::black);
    }
}

void main_window::initialize_view() {
    graphics_view_ = new QGraphicsView(game_scene_, this);
    graphics_view_->setRenderHint(QPainter::Antialiasing);
    graphics_view_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    graphics_view_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    graphics_view_->setAlignment(Qt::AlignCenter);
    setCentralWidget(graphics_view_);

    graphics_view_->setFocusPolicy(Qt::StrongFocus);
}

void main_window::initialize_game_environment() {
    // 确保场景是干净的
    cleanup_game_environment();

    // 初始化玩家
    player_manager_->initializePlayers(game_scene_);

    // 创建平台
    create_game_platforms();

    //创建记分板
    create_score_board();

    // 初始化血条
    if (!health_overlay_) {
        initialize_health_bars();
    }
}

void main_window::cleanup_game_environment() {
    // 停止游戏循环
    stop_game_loop();

    // 先清理所有技能效果
    if (skill_manager_) {
        skill_manager_->clearAllSkills();
    }

    // 清空平台列表
    floating_platforms_.clear();
    original_platform_colors_.clear();

    // 清理所有分身
    if (skill_manager_) {
        skill_manager_->clearAllShadowClones();
    }

    // 只有在游戏已经激活且玩家管理器存在时才清理玩家
    if (game_active_ && player_manager_ && game_scene_) {
        player_manager_->clearPlayers(game_scene_);
    }

    // 然后清理其他游戏对象
    if (game_scene_) {
        // 获取所有项目
        QList<QGraphicsItem*> items = game_scene_->items();

        // 删除除背景外的所有项目
        for (QGraphicsItem* item : items) {
            if (item != background_item_ && item->data(0).toString() != "background") {
                game_scene_->removeItem(item);
                delete item;
            }
        }
    }

    // 重置游戏激活状态
    game_active_ = false;

    // 重置血条和精力条（如果存在）
    if (health_energy_1_) {
        health_energy_1_->setHealth(100);
        health_energy_1_->setEnergy(100);
        health_energy_1_->setTargetHealth(100);
        health_energy_1_->setTargetEnergy(100);
    }
    if (health_energy_2_) {
        health_energy_2_->setHealth(100);
        health_energy_2_->setEnergy(100);
        health_energy_2_->setTargetHealth(100);
        health_energy_2_->setTargetEnergy(100);
    }

    // 隐藏UI组件但不删除，以便重复使用
    if (health_overlay_ && health_overlay_->isVisible()) {
        health_overlay_->hide();
    }
    if (score_board && score_board->isVisible()) {
        score_board->hide();
    }
    if (winner_label_ && winner_label_->isVisible()) {
        winner_label_->hide();
    }
}

void main_window::initialize_health_bars() {
    health_overlay_ = new QWidget(this);
    health_overlay_->setAttribute(Qt::WA_TransparentForMouseEvents);
    health_overlay_->setStyleSheet("background: transparent;");

    QHBoxLayout *main_layout = new QHBoxLayout(health_overlay_);
    main_layout->setContentsMargins(GameConstants::STATUS_WIDGET_HORIZONTAL_MARGIN,
                                  GameConstants::STATUS_WIDGET_VERTICAL_MARGIN,
                                  GameConstants::STATUS_WIDGET_HORIZONTAL_MARGIN, 0);
    main_layout->setSpacing(0);

    // 创建玩家1的复合控件（不反转）
    health_energy_1_ = new HealthEnergyWidget(false, this);

    // 创建玩家2的复合控件（反转）
    health_energy_2_ = new HealthEnergyWidget(true, this);

    // 设置初始样式 - 现在考虑反转状态
    health_energy_1_->updateHealthBarStyle(create_health_bar_style(QColor(0, 200, 80), false, false));
    health_energy_1_->updateEnergyBarStyle(create_energy_bar_style(false, false));

    health_energy_2_->updateHealthBarStyle(create_health_bar_style(QColor(0, 200, 80), false, true));
    health_energy_2_->updateEnergyBarStyle(create_energy_bar_style(false, true));

    main_layout->addWidget(health_energy_1_);
    main_layout->addStretch();
    main_layout->addWidget(health_energy_2_);

    health_overlay_->setGeometry(0, 0, width(), GameConstants::STATUS_WIDGET_HEIGHT + 30);
    health_overlay_->hide();
}

// ==================== 场景切换 ====================
void main_window::switch_to_game_scene() {
    cleanup_game_environment();

    // 设置玩家角色
    if (character_select_scene_) {
        player_manager_->setPlayerCharacter(PlayerManager::PlayerId::Player1,
                                          character_select_scene_->getSelectedCharacter(0));
        player_manager_->setPlayerCharacter(PlayerManager::PlayerId::Player2,
                                          character_select_scene_->getSelectedCharacter(1));
    }

    // 初始化游戏环境
    initialize_game_environment();

    // 标记游戏开始
    game_active_ = true;

    show_game_scene();
    start_game_loop();
}

void main_window::switch_to_start_scene() {
    stop_game_loop();

    // 只有在游戏进行中时才清理游戏环境
    if (game_active_) {
        cleanup_game_environment();
        game_active_ = false;  // 重置状态
    }

    // 安全隐藏UI组件（添加空指针检查）
    if (health_overlay_ && health_overlay_->isVisible()) {
        health_overlay_->hide();
    }
    if (score_board && score_board->isVisible()) {
        score_board->hide();
    }
    if (winner_label_ && winner_label_->isVisible()) {
        winner_label_->hide();
    }

    // 安全检查场景指针
    if (start_scene_ && graphics_view_) {
        graphics_view_->setScene(start_scene_);
        graphics_view_->setTransform(QTransform());
        graphics_view_->resetTransform();

        // 确保场景被正确设置
        start_scene_->setFocus();
    }

    setFocus();
}

void main_window::switch_to_character_select_scene() {
    stop_game_loop();

    if (health_overlay_) {
        health_overlay_->hide();
    }

    // 安全检查
    if (character_select_scene_ && graphics_view_) {
        graphics_view_->setScene(character_select_scene_);
        graphics_view_->setTransform(QTransform());
        graphics_view_->resetTransform();

        // 确保场景被正确设置
        character_select_scene_->setFocus();
    }

    setFocus();
}

void main_window::switch_to_settings_scene() {
    stop_game_loop();

    // 添加安全检查 - 只有在组件存在时才隐藏
    if (health_overlay_ && health_overlay_->isVisible()) {
        health_overlay_->hide();
    }
    if (score_board && score_board->isVisible()) {
        score_board->hide();
    }

    // 安全检查场景指针
    if (settings_scene_ && graphics_view_) {
        graphics_view_->setScene(settings_scene_);
        graphics_view_->setTransform(QTransform());
        graphics_view_->resetTransform();

        // 确保场景被正确设置
        settings_scene_->setFocus();
    }

    setFocus();
}

void main_window::switch_to_key_help_scene() {
    stop_game_loop();

    // 安全检查场景指针
    if (key_help_scene_ && graphics_view_) {
        graphics_view_->setScene(key_help_scene_);
        graphics_view_->setTransform(QTransform());
        graphics_view_->resetTransform();

        // 确保场景被正确设置
        key_help_scene_->setFocus();
    }

    setFocus();
}

void main_window::exit_application() {
    QApplication::quit();
}

// ==================== 游戏循环系统 ====================
void main_window::game_loop() {
    if (is_paused_) {
        return;
    }

    const qreal DELTA_TIME = GameConstants::FRAME_RATE_MS / 1000.0;

    process_player_input();

    if (player_manager_) {
        player_manager_->updatePhysics(DELTA_TIME);
        check_attack_collisions();
        player_manager_->checkRespawn(DELTA_TIME);
    }

    if (skill_manager_ && player_manager_) {
        player_entity* p1 = player_manager_->player1();
        player_entity* p2 = player_manager_->player2();

        if (p1) {
            bool p1_using_skill = p1->is_using_skill();
            if (p1_using_skill) {
                skill_manager_->checkSkill(p1, p2);
            }

            // 检测技能结束
            if (p1_was_using_skill_ && !p1_using_skill) {
                skill_manager_->resetSkillEffect(p1);
            }
            p1_was_using_skill_ = p1_using_skill;
        }

        if (p2) {
            bool p2_using_skill = p2->is_using_skill();
            if (p2_using_skill) {
                skill_manager_->checkSkill(p2, p1);
            }

            // 检测技能结束
            if (p2_was_using_skill_ && !p2_using_skill) {
                skill_manager_->resetSkillEffect(p2);
            }
            p2_was_using_skill_ = p2_using_skill;
        }

        // 持续更新分身
        if (p1) {
            skill_manager_->updateShadowClones(p1);
        }
        if (p2) {
            skill_manager_->updateShadowClones(p2);
        }

        // 更新持续伤害效果
        skill_manager_->updateContinuousEffects(DELTA_TIME);
    }

    update_health_bars();
    draw_debug_attack_hitboxes();
    update_camera();

    if (game_scene_) {
        game_scene_->update();
    }
}

void main_window::start_game_loop() {
    if (game_timer_ && !game_timer_->isActive()) {
        game_timer_->start(GameConstants::FRAME_RATE_MS);
    }
    setFocus();
}

void main_window::stop_game_loop() {
    if (game_timer_ && game_timer_->isActive()) {
        game_timer_->stop();
    }
}

void main_window::process_player_input() {
    if (!player_manager_) return;
    player_manager_->processInput(pressed_keys_);
}

void main_window::check_attack_collisions() {
    if (!player_manager_) return;

    player_entity* player1 = player_manager_->player1();
    player_entity* player2 = player_manager_->player2();

    if (!player1 || !player2) return;

    auto check_collision = [](player_entity *attacker, player_entity *target, main_window* myWindow) {
        if (!attacker || !target || !attacker->is_attacking() || target->is_dead() || target->is_invincible()) {
            return;
        }

        // 检查本次攻击是否还可以造成伤害
        if (!attacker->can_deal_damage_this_attack()) {
            return;
        }

        QPainterPath attack_hitbox = myWindow->attack_manager_->getAttackRange(attacker);
        QPainterPath target_collision_rect;
        target_collision_rect.addRect(target->mapToScene(target->get_collision_rect()).boundingRect());

        if (attack_hitbox.intersects(target_collision_rect)) {
            target->take_damage(attacker->get_attack_damage());
            if (attacker->get_character_id() == 1) attacker->gain_energy();
            // 标记本次攻击已造成伤害
            attacker->mark_damage_dealt_this_attack();
        }
    };

    check_collision(player1, player2, this);
    check_collision(player2, player1, this);
}

void main_window::update_camera() {
    if (!player_manager_ || !graphics_view_) return;

    player_entity* player1 = player_manager_->player1();
    player_entity* player2 = player_manager_->player2();

    if (!player1 || !player2) return;

    QRectF player1_collision = player1->mapToScene(player1->get_collision_rect()).boundingRect();
    QRectF player2_collision = player2->mapToScene(player2->get_collision_rect()).boundingRect();

    qreal p1_x = player1_collision.center().x();
    qreal p2_x = player2_collision.center().x();
    qreal p1_y = player1_collision.center().y();
    qreal p2_y = player2_collision.center().y();

    qreal min_x = qMin(p1_x, p2_x);
    qreal max_x = qMax(p1_x, p2_x);
    qreal min_y = qMin(p1_y, p2_y);
    qreal max_y = qMax(p1_y, p2_y);

    QSize view_size = graphics_view_->size();
    qreal required_width = (max_x - min_x) + GameConstants::CAMERA_MARGIN * 2;
    qreal required_height = (max_y - min_y) + GameConstants::CAMERA_MARGIN * 2;

    qreal scale_x = view_size.width() / required_width;
    qreal scale_y = view_size.height() / required_height;
    qreal target_scale = qMin(scale_x, scale_y);

    QRectF scene_rect = game_scene_->sceneRect();
    target_scale = qBound(GameConstants::MIN_CAMERA_SCALE, target_scale, GameConstants::MAX_CAMERA_SCALE);

    QTransform transform;
    transform.scale(target_scale, target_scale);
    graphics_view_->setTransform(transform);

    // 统一计算水平和竖直方向上的中心点
    qreal center_x = (p1_x + p2_x) / 2.0;
    qreal center_y = (p1_y + p2_y) / 2.0;

    // 确保摄像机不会超出场景边界
    qreal scaled_view_width = view_size.width() / target_scale;
    qreal scaled_view_height = view_size.height() / target_scale;

    qreal min_center_x = scaled_view_width / 2.0;
    qreal max_center_x = scene_rect.width() - scaled_view_width / 2.0;
    qreal min_center_y = scaled_view_height / 2.0;
    qreal max_center_y = scene_rect.height() - scaled_view_height / 2.0;

    center_x = qBound(min_center_x, center_x, max_center_x);
    center_y = qBound(min_center_y, center_y, max_center_y);

    graphics_view_->centerOn(QPointF(center_x, center_y));
}

// ==================== UI 系统 ====================
void main_window::update_health_bars() {
    if (!player_manager_) return;

    update_single_health_bar(PlayerManager::PlayerId::Player1, health_energy_1_);
    update_single_health_bar(PlayerManager::PlayerId::Player2, health_energy_2_);
}

void main_window::update_single_health_bar(PlayerManager::PlayerId player_id, HealthEnergyWidget *widget) {
    if (!widget) return;

    player_entity *player = player_manager_->getPlayer(player_id);
    if (!player) return;

    // 更新血条
    float health_percent = static_cast<float>(player->get_health()) / player->get_max_health();
    health_percent = qMax(0.0f, health_percent);
    int target_health = health_percent * 100;
    widget->setTargetHealth(target_health);

    bool is_low_health = health_percent < 0.2f;

    // 获取血条是否反转的信息
    bool inverted = (player_id == PlayerManager::PlayerId::Player2);
    widget->updateHealthBarStyle(create_health_bar_style(Qt::green, is_low_health, inverted));

    // 更新精力条
    float energy_percent = static_cast<float>(player->get_energy()) / player->get_max_energy();
    energy_percent = qMax(0.0f, energy_percent);
    int target_energy = energy_percent * 100;
    widget->setTargetEnergy(target_energy);

    // 简化的精力恢复延迟检测
    bool is_recovery_delayed = (player->get_energy() == 0);
    widget->updateEnergyBarStyle(create_energy_bar_style(is_recovery_delayed, inverted));

    // 更新技能冷却条
    qreal max_cooldown = player->get_stats().skillCooldown;
    qreal current_cooldown = player->get_skill_cooldown();
    float cooldown_percent = 1.0f;
    if (max_cooldown > 0) {
        cooldown_percent = (max_cooldown - current_cooldown) / max_cooldown;
        cooldown_percent = qMax(0.0f, qMin(1.0f, cooldown_percent));
    }
    int target_cooldown = cooldown_percent * 100;
    widget->setTargetCooldown(target_cooldown);

    bool is_cooling_down = (current_cooldown > 0);
    widget->updateCooldownBarStyle(create_cooldown_bar_style(is_cooling_down, inverted));
}

QString main_window::create_health_bar_style(const QColor& main_color, bool is_low_health, bool inverted) {
    const QColor chunk_color = is_low_health ? QColor(220, 20, 60) : main_color;
    QColor glow_color = chunk_color.lighter(150);
    QColor dark_color = chunk_color.darker(120);

    // 根据是否反转调整渐变方向
    QString gradient_direction;
    if (inverted) {
        gradient_direction = "x1:0, y1:0, x2:1, y2:0";
    } else {
        gradient_direction = "x1:1, y1:0, x2:0, y2:0";
    }

    return QString(
        "QProgressBar {"
        "    border: 2px solid #1A1A1A;"
        "    border-top-left-radius: 10px;"
        "    border-top-right-radius: 10px;"
        "    border-bottom-left-radius: 0px;"
        "    border-bottom-right-radius: 0px;"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "                               stop:0 #333333, stop:1 #1A1A1A);"
        "    text-align: center;"
        "    color: white;"
        "    font-weight: bold;"
        "    font-size: 12px;"
        "    padding: 3px;"
        "}"
        "QProgressBar::chunk {"
        "    border-top-left-radius: 6px;"
        "    border-top-right-radius: 6px;"
        "    border-bottom-left-radius: 0px;"
        "    border-bottom-right-radius: 0px;"
        "    background: qlineargradient(%1,"
        "                               stop:0 %2, stop:0.5 %3, stop:1 %4);"
        "    border: 1px solid %5;"
        "    box-shadow: 0 0 8px %5, 0 0 12px %5;"
        "}"
    ).arg(gradient_direction, glow_color.name(), chunk_color.name(), dark_color.name(), chunk_color.name());
}

QString main_window::create_energy_bar_style(bool is_recovery_delayed, bool inverted) {
    QColor main_color;

    if (is_recovery_delayed) {
        main_color = QColor(150, 150, 150);
    } else {
        main_color = QColor(70, 130, 255);
    }

    QColor glow_color = main_color.lighter(150);
    QColor dark_color = main_color.darker(120);

    // 根据是否反转调整渐变方向
    QString gradient_direction;
    if (inverted) {
        gradient_direction = "x1:0, y1:0, x2:1, y2:0";
    } else {
        gradient_direction = "x1:1, y1:0, x2:0, y2:0";
    }

    return QString(
        "QProgressBar {"
        "    border: 2px solid #1A1A1A;"
        "    border-top-left-radius: 0px;"
        "    border-top-right-radius: 0px;"
        "    border-bottom-left-radius: 0px;"
        "    border-bottom-right-radius: 0px;"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "                               stop:0 #333333, stop:1 #1A1A1A);"
        "    text-align: center;"
        "    color: white;"
        "    font-weight: bold;"
        "    font-size: 10px;"
        "    padding: 3px;"
        "    margin-top: -10px;"
        "}"
        "QProgressBar::chunk {"
        "    border-top-left-radius: 0px;"
        "    border-top-right-radius: 0px;"
        "    border-bottom-left-radius: 0px;"
        "    border-bottom-right-radius: 0px;"
        "    background: qlineargradient(%1,"
        "                               stop:0 %2, stop:0.5 %3, stop:1 %4);"
        "    border: 1px solid %5;"
        "    box-shadow: 0 0 6px %5, 0 0 10px %5;"
        "}"
    ).arg(gradient_direction, glow_color.name(), main_color.name(), dark_color.name(), main_color.name());
}

QString main_window::create_cooldown_bar_style(bool is_cooling_down, bool inverted) {
    QColor main_color;

    if (is_cooling_down) {
        main_color = QColor(218, 112, 214);
    } else {
        main_color = QColor(218, 112, 214);
    }

    QColor glow_color = main_color.lighter(150);
    QColor dark_color = main_color.darker(120);

    // 根据是否反转调整渐变方向
    QString gradient_direction;
    if (inverted) {
        gradient_direction = "x1:0, y1:0, x2:1, y2:0";
    } else {
        gradient_direction = "x1:1, y1:0, x2:0, y2:0";
    }

    return QString(
        "QProgressBar {"
        "    border: 2px solid #1A1A1A;"
        "    border-top-left-radius: 0px;"
        "    border-top-right-radius: 0px;"
        "    border-bottom-left-radius: 10px;"
        "    border-bottom-right-radius: 10px;"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "                               stop:0 #333333, stop:1 #1A1A1A);"
        "    text-align: center;"
        "    color: white;"
        "    font-weight: bold;"
        "    font-size: 10px;"
        "    padding: 3px;"
        "    margin-top: -10px;"
        "}"
        "QProgressBar::chunk {"
        "    border-top-left-radius: 0px;"
        "    border-top-right-radius: 0px;"
        "    border-bottom-left-radius: 6px;"
        "    border-bottom-right-radius: 6px;"
        "    background: qlineargradient(%1,"
        "                               stop:0 %2, stop:0.5 %3, stop:1 %4);"
        "    border: 1px solid %5;"
        "    box-shadow: 0 0 6px %5, 0 0 10px %5;"
        "}"
    ).arg(gradient_direction, glow_color.name(), main_color.name(), dark_color.name(), main_color.name());
}

void main_window::create_score_board() {
    auto [s1,s2] = player_manager_->getScore();
    score_board = new QLabel("0  -  0", this);
    score_board->setText(QString("%1  -  %2").arg(s1).arg(s2));
    score_board->setAlignment(Qt::AlignCenter);
    score_board->setFont(QFont("Consolas", 20, QFont::Bold));
    score_board->setStyleSheet(
        "QLabel {"
        "   color: white;"
        "   background-color: rgba(0, 0, 0, 120);"
        "   border-radius: 8px;"
        "   padding: 6px 20px;"
        "}"
    );

    int label_width = GameConstants::WINDOW_WIDTH - 2 * (GameConstants::STATUS_WIDGET_WIDTH + GameConstants::STATUS_WIDGET_HORIZONTAL_MARGIN);
    int label_height = GameConstants::STATUS_WIDGET_HEIGHT;
    int x = (width() - label_width) / 2;
    int y = GameConstants::STATUS_WIDGET_VERTICAL_MARGIN;
    score_board->setGeometry(x, y, label_width, label_height);
    score_board->show();
}

void main_window::update_board() {
    auto [s1, s2] = player_manager_->getScore();
    score_board->setText(QString("%1  -  %2").arg(s1).arg(s2));
    int score1 = player_manager_->getScore().first , score2 = player_manager_->getScore().second;
    if (score1 == GameConstants::WIN) win_scene(1);
    else if (score2 == GameConstants::WIN) win_scene(2);
}

// ==================== 游戏场景管理 ====================
void main_window::create_game_platforms() {
    using namespace GameConstants;

    // 清空平台列表
    floating_platforms_.clear();
    original_platform_colors_.clear();

    Platform *floating_platform1 = new Platform(
        (SCENE_WIDTH - SCENE_WIDTH * 0.22) / 2.0,
        GROUND_Y_TOP - 250.0,
        SCENE_WIDTH * 0.22,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    Platform *floating_platform2 = new Platform(
        0,
        GROUND_Y_TOP - 400.0,
        SCENE_WIDTH * 0.15,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    Platform *floating_platform3 = new Platform(
        SCENE_WIDTH * 0.85,
        GROUND_Y_TOP - 400.0,
        SCENE_WIDTH * 0.15,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    Platform *floating_platform4 = new Platform(
        SCENE_WIDTH * 0.4,
        GROUND_Y_TOP - 550.0,
        SCENE_WIDTH * 0.2,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    Platform *floating_platform5 = new Platform(
        SCENE_WIDTH * 0.18,
        GROUND_Y_TOP - 180.0,
        SCENE_WIDTH * 0.15,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    Platform *floating_platform6 = new Platform(
        SCENE_WIDTH * 0.67,
        GROUND_Y_TOP - 180.0,
        SCENE_WIDTH * 0.15,
        10.0,
        Platform::TerrainType::OneWayPlatform
    );

    // 保存悬空平台引用
    floating_platforms_ << floating_platform1 << floating_platform2 << floating_platform3
                       << floating_platform4 << floating_platform5 << floating_platform6;

    // 保存原始颜色
    for (Platform* platform : floating_platforms_) {
        original_platform_colors_[platform] = platform->brush().color();
    }

    Platform *main_ground = new Platform(0, GROUND_Y_TOP, SCENE_WIDTH, GROUND_HEIGHT, Platform::TerrainType::Ground);
    Platform *left_wall = new Platform(-WALL_THICKNESS, 0, WALL_THICKNESS, SCENE_HEIGHT, Platform::TerrainType::Wall);
    Platform *right_wall = new Platform(SCENE_WIDTH, 0, WALL_THICKNESS, SCENE_HEIGHT, Platform::TerrainType::Wall);

    add_platforms_to_scene({main_ground, left_wall, right_wall, floating_platform1, floating_platform2, floating_platform3, floating_platform4, floating_platform5, floating_platform6});
}

void main_window::add_platforms_to_scene(const QVector<Platform*> &platforms) {
    for (Platform *platform : platforms) {
        if (platform && game_scene_) {
            game_scene_->addItem(platform);
        }
    }
}

void main_window::show_game_scene() {
    graphics_view_->setScene(game_scene_);

    if (health_overlay_) {
        health_overlay_->show();
    }
}

void main_window::win_scene(int winner) {
    // 播放获胜动画
    showWinnerOverlay(winner);
    // 暂停游戏循环
    stop_game_loop();
    // 3秒后返回主菜单
    QTimer::singleShot(3000, this, &main_window::switch_to_start_scene);
}

void main_window::showWinnerOverlay(int type) {
    if (!winner_label_) {
        winner_label_ = new QLabel(this);
        winner_label_->setAlignment(Qt::AlignCenter);
        winner_label_->setAttribute(Qt::WA_TransparentForMouseEvents);
        winner_label_->hide();
    }

    QString text = (type == 1) ? "玩家一 胜利!" : "玩家二 胜利!";

    winner_label_->setText(text);
    winner_label_->setFont(QFont("Arial", 48, QFont::Bold));
    winner_label_->setStyleSheet(
        "QLabel {"
        "   color: #FFD700;"
        "   background-color: rgba(0, 0, 0, 180);"
        "   border: 4px solid #FFA500;"
        "   border-radius: 20px;"
        "   padding: 20px 40px;"
        "}"
    );

    // 初始状态
    int w = 600, h = 120;
    int x = (width() - w) / 2;
    int y = (height() - h) / 2 - 50;

    winner_label_->setGeometry(x, y, w, h);
    winner_label_->setWindowOpacity(0.0); // 完全透明
    winner_label_->show();
}

// ==================== 技能系统 ====================
void main_window::onChangeBackground(int backgroundId) {
    QString backgroundPath;

    switch(backgroundId) {
        case 1: // 藏狐嘤嘤技能背景
            backgroundPath = ":/backgrounds/2.png";
            break;
        default:
            backgroundPath = ":/backgrounds/0.png";
    }

    QPixmap bg(backgroundPath);
    if (!bg.isNull()) {
        bg = bg.scaled(GameConstants::SCENE_WIDTH, GameConstants::SCENE_HEIGHT,
                      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

        if (background_item_) {
            game_scene_->removeItem(background_item_);
            delete background_item_;
        }

        background_item_ = game_scene_->addPixmap(bg);
        background_item_->setPos(0, 0);
        background_item_->setZValue(-1000);
        background_item_->setData(0, "background");
    }
}

void main_window::onRestoreBackground() {
    onChangeBackground(0);
}

void main_window::onChangePlatformColor(int playerId, const QColor& color) {
    // 改变所有悬空平台的颜色
    for (Platform* platform : floating_platforms_) {
        if (platform && platform->getType() == Platform::TerrainType::OneWayPlatform) {
            // 保存原始颜色
            if (!original_platform_colors_.contains(platform)) {
                original_platform_colors_[platform] = platform->brush().color();
            }

            // 设置新颜色，增加一些发光效果
            QColor glowColor = color.lighter(150);
            platform->setBrush(QBrush(glowColor));
        }
    }
}

void main_window::onRestorePlatformColor() {
    // 恢复所有悬空平台的原始颜色
    for (Platform* platform : floating_platforms_) {
        if (platform && original_platform_colors_.contains(platform)) {
            QColor originalColor = original_platform_colors_[platform];
            platform->setBrush(QBrush(originalColor));
            platform->setPen(QPen(Qt::black));
        }
    }
}

// ==================== 输入处理 ====================
void main_window::keyPressEvent(QKeyEvent *event) {
    int key = event->key();

    if (key == Qt::Key_Escape) {
        if (graphics_view_->scene() == game_scene_) {
            toggle_pause();
        } else {
            switch_to_start_scene();
        }
        event->accept();
        return;
    }

    if (is_paused_) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right ||
        key == Qt::Key_N || key == Qt::Key_J || key == Qt::Key_K || key == Qt::Key_0 ||
        key == Qt::Key_1 || key == Qt::Key_2 || key == Qt::Key_L || key == Qt::Key_3) {
        pressed_keys_.insert(key);
        event->accept();
        } else {
            QMainWindow::keyPressEvent(event);
        }
}

void main_window::keyReleaseEvent(QKeyEvent *event) {
    int key = event->key();
    if (key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
        key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right ||
        key == Qt::Key_N || key == Qt::Key_J || key == Qt::Key_K || key == Qt::Key_0 ||
        key == Qt::Key_1 || key == Qt::Key_2 || key == Qt::Key_L || key == Qt::Key_3) {
        pressed_keys_.remove(key);
        event->accept();
        } else {
            QMainWindow::keyReleaseEvent(event);
        }
}

void main_window::toggle_pause() {
    is_paused_ = !is_paused_;

    if (is_paused_) {
        show_pause_overlay();
        stop_game_loop();
    } else {
        hide_pause_overlay();
        start_game_loop();
    }
}

// ==================== 窗口事件 ====================
void main_window::focusInEvent(QFocusEvent *event) {
    QMainWindow::focusInEvent(event);
    setFocus();
}

void main_window::focusOutEvent(QFocusEvent *event) {
    QMainWindow::focusOutEvent(event);
    pressed_keys_.clear();
}

void main_window::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    if (health_overlay_) {
        health_overlay_->setGeometry(0, 0, width(), GameConstants::STATUS_WIDGET_HEIGHT + 30);
    }

    if (pause_overlay_) {
        pause_overlay_->setGeometry(0, 0, width(), height());
    }
}

// ==================== 调试系统 ====================
void main_window::draw_debug_attack_hitboxes() {
    if (!game_scene_) return;

    remove_old_debug_items();
    draw_player_attack_hitbox(player_manager_->player1());
    draw_player_attack_hitbox(player_manager_->player2());
}

void main_window::draw_player_attack_hitbox(player_entity *player) {
    if (!player || !player->is_attacking()) return;

    QPainterPath hitbox = attack_manager_->getAttackRange(player);
    ShapeItem* toPaint = new ShapeItem(hitbox , QColorConstants::Yellow);
    toPaint->setData(0,"debug_attack_hitbox");
    game_scene_->addItem(toPaint);
}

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
        delete item;
    }
}

// ==================== 暂停系统 ====================
void main_window::create_pause_overlay() {
    pause_overlay_ = new QWidget(this);
    pause_overlay_->setStyleSheet("background-color: rgba(0, 0, 0, 150);"); // 半透明黑色背景
    pause_overlay_->setAttribute(Qt::WA_TransparentForMouseEvents, false);

    QVBoxLayout *main_layout = new QVBoxLayout(pause_overlay_);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->setAlignment(Qt::AlignCenter);

    QLabel *pause_label = new QLabel("Paused");
    pause_label->setStyleSheet("color: white; font-size: 48px; font-weight: bold;");
    pause_label->setAlignment(Qt::AlignCenter);

    return_to_menu_button_ = new QPushButton("Menu");
    return_to_menu_button_->setStyleSheet(
        "QPushButton {"
        "   background-color: #444444;"
        "   color: white;"
        "   border: 2px solid #333333;"
        "   border-radius: 10px;"
        "   padding: 10px 20px;"
        "   font-size: 18px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #555555;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #333333;"
        "}"
    );
    return_to_menu_button_->setFixedSize(200, 50);

    connect(return_to_menu_button_, &QPushButton::clicked, this, &main_window::on_return_to_menu_clicked);

    main_layout->addWidget(pause_label);
    main_layout->addWidget(return_to_menu_button_, 0, Qt::AlignCenter);

    pause_overlay_->hide();
}

void main_window::show_pause_overlay() {
    if (pause_overlay_) {
        pause_overlay_->setGeometry(0, 0, width(), height());
        pause_overlay_->show();
        pause_overlay_->raise();
    }
}

void main_window::hide_pause_overlay() {
    if (pause_overlay_) {
        pause_overlay_->hide();
    }
}

void main_window::on_return_to_menu_clicked() {
    is_paused_ = false;
    hide_pause_overlay();
    stop_game_loop();
    switch_to_start_scene();
}