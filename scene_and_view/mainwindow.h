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
#include "player.h"
#include "start_scene.h"
#include "settings_scene.h"
#include "character_select_scene.h"
#include "player_manager.h"
#include "game_constants.h"
#include "attack_manager.h"
#include "health_energy_widget.h"

class Platform;

class main_window : public QMainWindow {
    Q_OBJECT

private slots:
    void game_loop();
    void switch_to_game_scene();
    void switch_to_start_scene();
    void switch_to_settings_scene();
    void switch_to_character_select_scene();
    void exit_application();
    void on_return_to_menu_clicked();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

public:
    main_window(QWidget *parent = nullptr);
    ~main_window() override;

    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    void initialize_scene();
    void initialize_view();
    void initialize_game_environment();
    void cleanup_game_environment();
    void initialize_health_bars();

    void process_player_input();
    void check_attack_collisions();
    void update_camera();
    void update_health_bars();

    void create_game_platforms();
    void add_platforms_to_scene(const QVector<Platform*> &platforms);

    // 更新血条样式函数声明，添加inverted参数
    QString create_health_bar_style(const QColor& main_color, bool is_low_health = false, bool inverted = false);
    QString create_energy_bar_style(bool is_recovery_delayed = false, bool inverted = false);

    void draw_debug_attack_hitboxes();
    void draw_player_attack_hitbox(player *player);
    void remove_old_debug_items();

    void show_game_scene();
    void start_game_loop();
    void stop_game_loop();
    void update_single_health_bar(PlayerManager::PlayerId player_id, HealthEnergyWidget *widget);

    void toggle_pause();
    void create_pause_overlay();
    void show_pause_overlay();
    void hide_pause_overlay();

    QGraphicsView *graphics_view_ = nullptr;
    QGraphicsPixmapItem *background_item_ = nullptr;
    QGraphicsScene *game_scene_ = nullptr;
    start_scene *start_scene_ = nullptr;
    settings_scene *settings_scene_ = nullptr;
    character_select_scene *character_select_scene_ = nullptr;
    PlayerManager *player_manager_ = nullptr;
    attack_manager *attack_manager_ = nullptr;

    QTimer *game_timer_ = nullptr;

    QWidget *health_overlay_ = nullptr;

    HealthEnergyWidget *health_energy_1_ = nullptr;
    HealthEnergyWidget *health_energy_2_ = nullptr;

    QWidget *pause_overlay_ = nullptr;
    QPushButton *return_to_menu_button_ = nullptr;
    bool is_paused_ = false;

    QSet<int> pressed_keys_;
    bool player1_attack_pressed_ = false;
    bool player2_attack_pressed_ = false;
};

#endif