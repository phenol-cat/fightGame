#ifndef CHARACTER_SELECT_SCENE_H
#define CHARACTER_SELECT_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>
#include "../common/game_config.h"

class character_selection : public QGraphicsScene {
    Q_OBJECT

public:
    struct CharacterInfo {
        int id;
        QString name;
        QColor color;
    };

    character_selection(QObject *parent = nullptr);
    ~character_selection() override;

    int getSelectedCharacter(int player) const { return selected_characters_[player]; }
    void switch_to_player(int player); // 切换到指定玩家

signals:
    void start_game();
    void back_to_menu();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    // 初始化函数
    void init_ui();

    // UI 创建函数
    void create_title();
    void create_avatar_frames();
    void create_character_selection();
    void create_buttons();

    // 更新函数
    void update_player_display();
    void update_character_display();
    void update_avatar_frames();

    // UI 元素
    QGraphicsTextItem *title_text_ = nullptr;

    // 角色信息
    CharacterInfo characters_[GameConstants::CHARACTER_COUNT] = {
        {0, "藏狐嘤嘤", QColor(65, 105, 225)},
        {1, "向日葵女皇", QColor(220, 20, 60)},
        {2, "高雅人士", QColor(34, 139, 34)},
        {3, "择玉鹿", QColor(255, 140, 0)},
        {4, "钢铁之躯", QColor(138, 43, 226)}
    };

    // 角色选择元素
    QGraphicsRectItem *character_boxes_[2][GameConstants::CHARACTER_COUNT];
    QGraphicsPixmapItem *character_icons_[2][GameConstants::CHARACTER_COUNT];
    QGraphicsTextItem *character_names_[2][GameConstants::CHARACTER_COUNT];

    // 玩家状态
    int selected_characters_[2] = {0, 0};
    int current_player_selecting_ = 0;
    bool player_confirmed_[2] = {false, false};
    QGraphicsTextItem *player_labels_[2];

    // 头像框元素
    QGraphicsRectItem *avatar_frames_[2] = {nullptr, nullptr};
    QGraphicsPixmapItem *avatar_images_[2] = {nullptr, nullptr};
    QGraphicsTextItem *avatar_labels_[2] = {nullptr, nullptr};
    QGraphicsTextItem *avatar_character_names_[2] = {nullptr, nullptr};

    // 按钮元素
    QGraphicsRectItem *start_button_ = nullptr;
    QGraphicsTextItem *start_text_ = nullptr;
    QGraphicsRectItem *back_button_ = nullptr;
    QGraphicsTextItem *back_text_ = nullptr;
    QGraphicsRectItem *confirm_button_ = nullptr;
    QGraphicsTextItem *confirm_text_ = nullptr;
    QGraphicsRectItem *change_button_ = nullptr;
    QGraphicsTextItem *change_text_ = nullptr;

    // 常量
    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
    static constexpr qreal BUTTON_SPACING = GameConstants::UI_BUTTON_SPACING;
    static constexpr qreal CHARACTER_BOX_SIZE = GameConstants::CHARACTER_BOX_SIZE;
    static constexpr qreal CHARACTER_SPACING = GameConstants::CHARACTER_SPACING;
};

#endif