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

signals:
    void start_game();
    void back_to_menu();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void init_ui();
    void create_title();
    void create_character_selection();
    void create_avatar_frames();  // 创建头像框
    void create_buttons();
    void update_player_display();  // 更新玩家显示
    void update_character_display(); // 更新角色显示
    void update_avatar_frames();  // 更新头像框
    void switch_to_player(int player); // 切换到指定玩家

    QGraphicsTextItem *title_text_ = nullptr;

    CharacterInfo characters_[GameConstants::CHARACTER_COUNT] = {
        {0, "藏狐嘤嘤", QColor(65, 105, 225)},
        {1, "向日葵女皇", QColor(220, 20, 60)},
        {2, "高雅人士", QColor(34, 139, 34)},
        {3, "择玉鹿", QColor(255, 140, 0)},
        {4, "钢铁之躯", QColor(138, 43, 226)}
    };

    QGraphicsRectItem *character_boxes_[2][GameConstants::CHARACTER_COUNT];
    QGraphicsPixmapItem *character_icons_[2][GameConstants::CHARACTER_COUNT];  // Character icons
    QGraphicsTextItem *character_names_[2][GameConstants::CHARACTER_COUNT];
    int selected_characters_[2] = {0, 0};
    int current_player_selecting_ = 0;
    QGraphicsTextItem *player_labels_[2];
    bool player_confirmed_[2] = {false, false};  // 记录玩家确认状态

    // Avatar frames
    QGraphicsRectItem *avatar_frames_[2] = {nullptr, nullptr};  // 头像框边框
    QGraphicsPixmapItem *avatar_images_[2] = {nullptr, nullptr};  // 头像图片
    QGraphicsTextItem *avatar_labels_[2] = {nullptr, nullptr};  // 头像框标签
    QGraphicsTextItem *avatar_character_names_[2] = {nullptr, nullptr};  // 选中角色名称

    QGraphicsRectItem *start_button_ = nullptr;
    QGraphicsTextItem *start_text_ = nullptr;
    QGraphicsRectItem *back_button_ = nullptr;
    QGraphicsTextItem *back_text_ = nullptr;
    QGraphicsRectItem *confirm_button_ = nullptr;  // 确认按钮
    QGraphicsTextItem *confirm_text_ = nullptr;    // 确认按钮文本
    QGraphicsRectItem *change_button_ = nullptr;   // 修改选择按钮
    QGraphicsTextItem *change_text_ = nullptr;     // 修改选择按钮文本

    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
    static constexpr qreal BUTTON_SPACING = GameConstants::UI_BUTTON_SPACING;
    static constexpr qreal CHARACTER_BOX_SIZE = GameConstants::CHARACTER_BOX_SIZE;
    static constexpr qreal CHARACTER_SPACING = GameConstants::CHARACTER_SPACING;
};

#endif