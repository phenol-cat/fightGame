#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QProgressBar>
#include <QHBoxLayout>
#include <QWidget>
#include <QVector>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QPropertyAnimation>
#include <QSet>

#include "../entities/player_entity.h"
#include "../scenes/main_menu.h"
#include "../scenes/settings.h"
#include "../scenes/character_selection.h"
#include "../systems/player_system.h"
#include "../scenes/key_help_scene.h"
#include "../common/game_config.h"
#include "../systems/combat_system.h"
#include "../widgets/player_status_widget.h"
#include "../systems/skill_system.h"

class Platform;

class main_window : public QMainWindow {
    Q_OBJECT

public:
    main_window(QWidget *parent = nullptr);
    ~main_window() override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private slots:
    // 场景切换
    void switch_to_game_scene();
    void switch_to_start_scene();
    void switch_to_settings_scene();
    void switch_to_character_select_scene();
    void switch_to_key_help_scene();
    void exit_application();

    // 游戏循环
    void game_loop();
    void update_board();

    // 技能系统
    void onChangeBackground(int backgroundId);
    void onRestoreBackground();
    void onChangePlatformColor(int playerId, const QColor& color);
    void onRestorePlatformColor();

    // 暂停系统
    void on_return_to_menu_clicked();

private:
    // 初始化系统
    void initialize_scene();
    void initialize_view();
    void initialize_game_environment();
    void cleanup_game_environment();
    void initialize_health_bars();
    void create_score_board();
    void create_pause_overlay();

    // 游戏场景管理
    void create_game_platforms();
    void add_platforms_to_scene(const QVector<Platform*> &platforms);
    void show_game_scene();
    void win_scene(int type);
    void showWinnerOverlay(int type);

    // 游戏循环系统
    void start_game_loop();
    void stop_game_loop();
    void process_player_input();
    void check_attack_collisions();
    void update_camera();

    // UI 系统
    void update_health_bars();
    void update_single_health_bar(PlayerManager::PlayerId player_id, HealthEnergyWidget *widget);
    QString create_health_bar_style(const QColor& main_color, bool is_low_health = false, bool inverted = false);
    QString create_energy_bar_style(bool is_recovery_delayed = false, bool inverted = false);
    QString create_cooldown_bar_style(bool is_cooling_down = false, bool inverted = false);

    // 输入处理
    void toggle_pause();

    // 调试系统
    void draw_debug_attack_hitboxes();
    void draw_player_attack_hitbox(player_entity *player);
    void remove_old_debug_items();

    // 暂停系统
    void show_pause_overlay();
    void hide_pause_overlay();

    // 核心组件
    QGraphicsView *graphics_view_ = nullptr;
    QGraphicsScene *game_scene_ = nullptr;
    QGraphicsPixmapItem *background_item_ = nullptr;

    // 游戏管理器
    PlayerManager *player_manager_ = nullptr;
    combat_system *attack_manager_ = nullptr;
    SkillManager *skill_manager_ = nullptr;

    // 场景系统
    main_menu *start_scene_ = nullptr;
    settings *settings_scene_ = nullptr;
    character_selection *character_select_scene_ = nullptr;
    key_help_scene *key_help_scene_ = nullptr;

    // UI 组件
    QWidget *health_overlay_ = nullptr;
    HealthEnergyWidget *health_energy_1_ = nullptr;
    HealthEnergyWidget *health_energy_2_ = nullptr;
    QLabel *score_board = nullptr;
    QLabel* winner_label_ = nullptr;

    // 暂停系统
    QWidget *pause_overlay_ = nullptr;
    QPushButton *return_to_menu_button_ = nullptr;
    bool is_paused_ = false;

    // 输入系统
    QSet<int> pressed_keys_;
    QTimer *game_timer_ = nullptr;

    // 游戏状态
    bool game_active_ = false;

    // 平台颜色管理
    QVector<Platform*> floating_platforms_;
    QMap<Platform*, QColor> original_platform_colors_;

    // 背景管理
    int default_background_id_ = 1;

    // 追踪技能状态（用于检测技能结束）
    bool p1_was_using_skill_ = false;
    bool p2_was_using_skill_ = false;
};

#endif