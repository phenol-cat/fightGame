#include "character_select_scene.h"
#include "../common/config_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>

character_select_scene::character_select_scene(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);
    setBackgroundBrush(QBrush(Qt::black));

    init_ui();
}

character_select_scene::~character_select_scene() {
}

void character_select_scene::init_ui() {
    create_title();
    create_character_selection();
    create_buttons();
}

void character_select_scene::create_title() {
    title_text_ = new QGraphicsTextItem("Select Characters");
    QFont title_font("Arial", 48, QFont::Bold);
    title_text_->setFont(title_font);
    title_text_->setDefaultTextColor(Qt::white);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void character_select_scene::create_character_selection() {
    QFont label_font("Arial", 20, QFont::Bold);

    player_labels_[0] = new QGraphicsTextItem("Player 1: Select Character");
    player_labels_[0]->setFont(label_font);
    player_labels_[0]->setDefaultTextColor(Qt::white);

    player_labels_[1] = new QGraphicsTextItem("Player 2: Select Character");
    player_labels_[1]->setFont(label_font);
    player_labels_[1]->setDefaultTextColor(Qt::white);

    qreal label_x = (sceneRect().width() - player_labels_[0]->boundingRect().width()) / 2;
    player_labels_[0]->setPos(label_x, GameConstants::UI_CHARACTER_LABEL_Y);
    player_labels_[1]->setPos(label_x, GameConstants::UI_CHARACTER_LABEL_Y);

    addItem(player_labels_[0]);
    addItem(player_labels_[1]);

    // 初始时隐藏玩家2的标签
    player_labels_[1]->setVisible(false);

    qreal total_width = GameConstants::CHARACTER_COUNT * CHARACTER_BOX_SIZE + (GameConstants::CHARACTER_COUNT - 1) * CHARACTER_SPACING;
    qreal start_x = (sceneRect().width() - total_width) / 2;
    qreal start_y = GameConstants::UI_CHARACTER_BOXES_Y;

    for (int player = 0; player < 2; player++) {
        for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
            character_boxes_[player][i] = new QGraphicsRectItem(0, 0, CHARACTER_BOX_SIZE, CHARACTER_BOX_SIZE);
            character_boxes_[player][i]->setPos(start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING), start_y);

            QPen pen(Qt::white, 2);
            character_boxes_[player][i]->setPen(pen);

            if (i == selected_characters_[player]) {
                character_boxes_[player][i]->setBrush(QBrush(characters_[i].color.lighter(150)));
            } else {
                character_boxes_[player][i]->setBrush(QBrush(characters_[i].color));
            }

            character_names_[player][i] = new QGraphicsTextItem(characters_[i].name);
            QFont name_font("Arial", 10);
            character_names_[player][i]->setFont(name_font);
            character_names_[player][i]->setDefaultTextColor(Qt::white);

            qreal text_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING) +
                          (CHARACTER_BOX_SIZE - character_names_[player][i]->boundingRect().width()) / 2;
            qreal text_y = start_y + CHARACTER_BOX_SIZE + 5;
            character_names_[player][i]->setPos(text_x, text_y);

            addItem(character_boxes_[player][i]);
            addItem(character_names_[player][i]);

            if (player == 1) {
                character_boxes_[player][i]->setVisible(false);
                character_names_[player][i]->setVisible(false);
            }
        }
    }
}

void character_select_scene::create_buttons() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();
    QColor buttonColor = config.getButtonColor();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor textColor = config.getTextColor();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();

    // 创建确认按钮
    confirm_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    confirm_button_->setBrush(QBrush(buttonColor));
    confirm_button_->setPen(QPen(Qt::white, 2));
    confirm_button_->setVisible(true);  // 初始可见

    confirm_text_ = new QGraphicsTextItem("Confirm");
    QFont button_font("Arial", 20, QFont::Bold);
    confirm_text_->setFont(button_font);
    confirm_text_->setDefaultTextColor(textColor);
    confirm_text_->setVisible(true);

    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal confirm_y = GameConstants::UI_CHARACTER_CONFIRM_Y;

    confirm_button_->setPos(buttons_x, confirm_y);
    qreal text_x = buttons_x + (button_width - confirm_text_->boundingRect().width()) / 2;
    qreal text_y = confirm_y + (button_height - confirm_text_->boundingRect().height()) / 2;
    confirm_text_->setPos(text_x, text_y);

    confirm_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(confirm_button_);
    addItem(confirm_text_);

    // 创建修改选择按钮（与确认按钮同一位置）
    change_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    change_button_->setBrush(QBrush(buttonColor));
    change_button_->setPen(QPen(Qt::white, 2));
    change_button_->setVisible(false);  // 初始隐藏

    change_text_ = new QGraphicsTextItem("Change Selection");
    change_text_->setFont(button_font);
    change_text_->setDefaultTextColor(textColor);
    change_text_->setVisible(false);

    // 与确认按钮同一位置
    change_button_->setPos(buttons_x, confirm_y);
    text_x = buttons_x + (button_width - change_text_->boundingRect().width()) / 2;
    text_y = confirm_y + (button_height - change_text_->boundingRect().height()) / 2;
    change_text_->setPos(text_x, text_y);

    change_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(change_button_);
    addItem(change_text_);

    // 创建开始游戏按钮
    start_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    start_button_->setBrush(QBrush(buttonColor));
    start_button_->setPen(QPen(Qt::white, 2));
    start_button_->setVisible(false);

    start_text_ = new QGraphicsTextItem("Start Game");
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(textColor);
    start_text_->setVisible(false);

    qreal start_y = confirm_y + button_height + BUTTON_SPACING;

    start_button_->setPos(buttons_x, start_y);
    text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    start_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(start_button_);
    addItem(start_text_);

    // 创建返回按钮
    back_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    back_button_->setBrush(QBrush(buttonColor));
    back_button_->setPen(QPen(Qt::white, 2));

    back_text_ = new QGraphicsTextItem("Back");
    back_text_->setFont(button_font);
    back_text_->setDefaultTextColor(textColor);

    qreal back_y = start_y + button_height + BUTTON_SPACING;

    back_button_->setPos(buttons_x, back_y);
    text_x = buttons_x + (button_width - back_text_->boundingRect().width()) / 2;
    text_y = back_y + (button_height - back_text_->boundingRect().height()) / 2;
    back_text_->setPos(text_x, text_y);

    back_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(back_button_);
    addItem(back_text_);
}

void character_select_scene::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (!player_confirmed_[current_player_selecting_]) {
            // 确认当前玩家选择
            player_confirmed_[current_player_selecting_] = true;

            if (player_confirmed_[0] && player_confirmed_[1]) {
                // 两个玩家都确认了，将Confirm按钮替换为Change Selection按钮，并显示开始游戏按钮
                confirm_button_->setVisible(false);
                confirm_text_->setVisible(false);
                change_button_->setVisible(true);
                change_text_->setVisible(true);
                start_button_->setVisible(true);
                start_text_->setVisible(true);
            } else {
                // 切换到另一个玩家
                current_player_selecting_ = 1 - current_player_selecting_;
                update_player_display();
            }
        } else {
            // 如果已经确认，按Enter键开始游戏（当开始按钮可见时）
            if (start_button_->isVisible()) {
                emit start_game();
            }
        }
        return;
    } else if (event->key() == Qt::Key_Escape) {
        emit back_to_menu();
    } else if (event->key() == Qt::Key_Tab) {
        // 只在未确认状态下允许切换玩家
        if (!player_confirmed_[0] || !player_confirmed_[1]) {
            current_player_selecting_ = 1 - current_player_selecting_;
            update_player_display();
        }
        return;
    } else if (event->key() == Qt::Key_Left) {
        if (!player_confirmed_[current_player_selecting_]) {
            selected_characters_[current_player_selecting_] =
                (selected_characters_[current_player_selecting_] + GameConstants::CHARACTER_COUNT - 1) % GameConstants::CHARACTER_COUNT;
            update_character_display();
        }
    } else if (event->key() == Qt::Key_Right) {
        if (!player_confirmed_[current_player_selecting_]) {
            selected_characters_[current_player_selecting_] =
                (selected_characters_[current_player_selecting_] + 1) % GameConstants::CHARACTER_COUNT;
            update_character_display();
        }
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void character_select_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    // 检查角色选择框点击
    for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
        if (character_boxes_[current_player_selecting_][i] &&
            character_boxes_[current_player_selecting_][i]->contains(
                character_boxes_[current_player_selecting_][i]->mapFromScene(scene_pos))) {

            if (!player_confirmed_[current_player_selecting_]) {
                selected_characters_[current_player_selecting_] = i;
                update_character_display();
            }
            event->accept();
            return;
        }
    }

    // 检查确认按钮点击
    if (confirm_button_ && confirm_button_->isVisible() &&
        confirm_button_->contains(confirm_button_->mapFromScene(scene_pos))) {

        player_confirmed_[current_player_selecting_] = true;

        if (player_confirmed_[0] && player_confirmed_[1]) {
            // 两个玩家都确认了，将Confirm按钮替换为Change Selection按钮
            confirm_button_->setVisible(false);
            confirm_text_->setVisible(false);
            change_button_->setVisible(true);
            change_text_->setVisible(true);
            start_button_->setVisible(true);
            start_text_->setVisible(true);
        } else {
            // 切换到另一个玩家
            current_player_selecting_ = 1 - current_player_selecting_;
            update_player_display();
        }
        event->accept();
        return;
    }

    // 检查修改选择按钮点击
    if (change_button_ && change_button_->isVisible() &&
        change_button_->contains(change_button_->mapFromScene(scene_pos))) {

        // 完全重置选择流程
        player_confirmed_[0] = false;
        player_confirmed_[1] = false;
        current_player_selecting_ = 0;

        // 重置为初始状态
        confirm_button_->setVisible(true);
        confirm_text_->setVisible(true);
        change_button_->setVisible(false);
        change_text_->setVisible(false);
        start_button_->setVisible(false);
        start_text_->setVisible(false);

        // 重置玩家标签显示
        player_labels_[0]->setVisible(true);
        player_labels_[1]->setVisible(false);

        // 重置角色选择框显示
        for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
            character_boxes_[0][i]->setVisible(true);
            character_names_[0][i]->setVisible(true);
            character_boxes_[1][i]->setVisible(false);
            character_names_[1][i]->setVisible(false);

            // 更新选择框样式
            QColor boxColor1 = characters_[i].color;
            if (i == selected_characters_[0]) {
                boxColor1 = boxColor1.lighter(150);
            }
            character_boxes_[0][i]->setBrush(QBrush(boxColor1));

            QColor boxColor2 = characters_[i].color;
            if (i == selected_characters_[1]) {
                boxColor2 = boxColor2.lighter(150);
            }
            character_boxes_[1][i]->setBrush(QBrush(boxColor2));
        }

        event->accept();
        return;
    }

    // 检查开始游戏按钮点击
    if (start_button_ && start_button_->isVisible() &&
        start_button_->contains(start_button_->mapFromScene(scene_pos))) {
        emit start_game();
        event->accept();
        return;
    }

    // 检查返回按钮点击
    if (back_button_ && back_button_->contains(back_button_->mapFromScene(scene_pos))) {
        emit back_to_menu();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

// 更新玩家显示
void character_select_scene::update_player_display() {
    // 更新玩家标签显示
    player_labels_[0]->setVisible(current_player_selecting_ == 0);
    player_labels_[1]->setVisible(current_player_selecting_ == 1);

    // 更新角色选择框显示
    for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
        character_boxes_[0][i]->setVisible(current_player_selecting_ == 0);
        character_names_[0][i]->setVisible(current_player_selecting_ == 0);
        character_boxes_[1][i]->setVisible(current_player_selecting_ == 1);
        character_names_[1][i]->setVisible(current_player_selecting_ == 1);

        // 更新选择框样式
        QColor boxColor = characters_[i].color;
        if (i == selected_characters_[current_player_selecting_]) {
            boxColor = boxColor.lighter(150);
        }
        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(boxColor));
    }
}

// 更新角色显示
void character_select_scene::update_character_display() {
    for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
        QColor boxColor = characters_[i].color;
        if (i == selected_characters_[current_player_selecting_]) {
            boxColor = boxColor.lighter(150);
        }
        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(boxColor));
    }
}

// 切换到指定玩家
void character_select_scene::switch_to_player(int player) {
    if (player < 0 || player > 1) return;

    current_player_selecting_ = player;
    update_player_display();
}

void character_select_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    ConfigManager& config = ConfigManager::getInstance();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor buttonColor = config.getButtonColor();

    QPointF scene_pos = event->scenePos();

    // 更新所有按钮的悬停效果
    auto updateButtonHover = [&](QGraphicsRectItem* button) {
        if (button) {
            if (button->contains(button->mapFromScene(scene_pos))) {
                button->setBrush(QBrush(buttonHoverColor));
            } else {
                button->setBrush(QBrush(buttonColor));
            }
        }
    };

    updateButtonHover(confirm_button_);
    updateButtonHover(change_button_);
    updateButtonHover(start_button_);
    updateButtonHover(back_button_);

    QGraphicsScene::mouseMoveEvent(event);
}