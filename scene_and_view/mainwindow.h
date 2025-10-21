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
#include "player.h"
#include "start_scene.h"
#include "player_manager.h"
#include "game_constants.h"

class Platform;

// 主窗口类，负责管理游戏界面和逻辑
class main_window : public QMainWindow {
    Q_OBJECT

private slots:
    // 游戏主循环
    void game_loop();
    // 切换到游戏场景
    void switch_to_game_scene();
    // 切换到开始场景
    void switch_to_start_scene();
    // 退出应用程序
    void exit_application();

protected:
    // 窗口大小改变事件处理
    void resizeEvent(QResizeEvent *event) override;
    // 获得焦点事件处理
    void focusInEvent(QFocusEvent *event) override;
    // 失去焦点事件处理
    void focusOutEvent(QFocusEvent *event) override;

public:
    // 构造函数
    main_window(QWidget *parent = nullptr);
    // 析构函数
    ~main_window() override;

    // 键盘按下事件处理
    void keyPressEvent(QKeyEvent *event) override;
    // 键盘释放事件处理
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    // 初始化方法

    // 初始化游戏场景
    void initialize_scene();
    // 初始化图形视图
    void initialize_view();
    // 初始化游戏环境
    void initialize_game_environment();
    // 初始化血条界面
    void initialize_health_bars();

    // 游戏逻辑方法

    // 处理玩家输入
    void process_player_input();
    // 检查攻击碰撞
    void check_attack_collisions();
    // 更新摄像机视角
    void update_camera();
    // 更新血条显示
    void update_health_bars();

    // UI 方法

    // 创建游戏平台
    void create_game_platforms();
    // 将平台添加到场景中
    void add_platforms_to_scene(const QVector<Platform*> &platforms);
    // 创建血条样式表
    QString create_health_bar_style(const QColor& main_color, bool is_low_health = false);

    // 调试方法

    // 绘制调试攻击判定框
    void draw_debug_attack_hitboxes();
    // 绘制玩家攻击判定框
    void draw_player_attack_hitbox(player *player);
    // 移除旧的调试项
    void remove_old_debug_items();

    // 工具方法

    // 显示游戏场景
    void show_game_scene();
    // 启动游戏循环
    void start_game_loop();
    // 停止游戏循环
    void stop_game_loop();
    // 更新单个血条
    void update_single_health_bar(PlayerManager::PlayerId player_id, QProgressBar *health_bar, const QColor &color);

    // 成员变量

    QGraphicsView *graphics_view_ = nullptr;        // 图形视图，用于显示场景
    QGraphicsScene *game_scene_ = nullptr;          // 游戏场景
    start_scene *start_scene_ = nullptr;            // 开始场景
    PlayerManager *player_manager_ = nullptr;       // 玩家管理器
    QTimer *game_timer_ = nullptr;                  // 游戏定时器

    // UI 组件

    QWidget *health_overlay_ = nullptr;             // 血条覆盖层
    QProgressBar *health_bar_1_ = nullptr;          // 玩家1血条
    QProgressBar *health_bar_2_ = nullptr;          // 玩家2血条

    // 输入状态

    QSet<int> pressed_keys_;                        // 当前按下的按键集合
    bool player1_attack_pressed_ = false;           // 玩家1攻击按键状态
    bool player2_attack_pressed_ = false;           // 玩家2攻击按键状态
};

#endif