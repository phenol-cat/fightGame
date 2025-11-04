#include "character_select_scene.h"
#include "config_manager.h"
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

    qreal total_width = CHARACTER_COUNT * CHARACTER_BOX_SIZE + (CHARACTER_COUNT - 1) * CHARACTER_SPACING;
    qreal start_x = (sceneRect().width() - total_width) / 2;
    qreal start_y = GameConstants::UI_CHARACTER_BOXES_Y;

    for (int player = 0; player < 2; player++) {
        for (int i = 0; i < CHARACTER_COUNT; i++) {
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

    // 创建确认按钮（用于玩家选择后确认）
    confirm_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    confirm_button_->setBrush(QBrush(buttonColor));
    confirm_button_->setPen(QPen(Qt::white, 2));
    confirm_button_->setVisible(false);

    confirm_text_ = new QGraphicsTextItem("Confirm");
    QFont button_font("Arial", 20, QFont::Bold);
    confirm_text_->setFont(button_font);
    confirm_text_->setDefaultTextColor(textColor);
    confirm_text_->setVisible(false);

    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal confirm_y = GameConstants::UI_CHARACTER_CONFIRM_Y;

    confirm_button_->setPos(buttons_x, confirm_y);
    qreal text_x = buttons_x + (button_width - confirm_text_->boundingRect().width()) / 2;
    qreal text_y = confirm_y + (button_height - confirm_text_->boundingRect().height()) / 2;
    confirm_text_->setPos(text_x, text_y);

    confirm_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(confirm_button_);
    addItem(confirm_text_);

    // 创建开始游戏按钮，初始时隐藏
    start_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    start_button_->setBrush(QBrush(buttonColor));
    start_button_->setPen(QPen(Qt::white, 2));
    start_button_->setVisible(false); // 初始时隐藏

    start_text_ = new QGraphicsTextItem("Start Game");
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(textColor);
    start_text_->setVisible(false); // 初始时隐藏

    qreal start_y = confirm_y + button_height + BUTTON_SPACING;

    start_button_->setPos(buttons_x, start_y);
    text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    start_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(start_button_);
    addItem(start_text_);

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
        if (current_player_selecting_ == 0 && confirm_button_->isVisible()) {
            // 玩家1确认选择，切换到玩家2
            current_player_selecting_ = 1;
            player_labels_[0]->setVisible(false);
            player_labels_[1]->setVisible(true);

            for (int i = 0; i < CHARACTER_COUNT; i++) {
                character_boxes_[0][i]->setVisible(false);
                character_names_[0][i]->setVisible(false);
                character_boxes_[1][i]->setVisible(true);
                character_names_[1][i]->setVisible(true);
            }

            // 隐藏确认按钮
            confirm_button_->setVisible(false);
            confirm_text_->setVisible(false);
            return;
        } else if (current_player_selecting_ == 1 && confirm_button_->isVisible()) {
            // 玩家2确认选择，显示开始游戏按钮
            confirm_button_->setVisible(false);
            confirm_text_->setVisible(false);
            start_button_->setVisible(true);
            start_text_->setVisible(true);
            return;
        }
        // 如果开始按钮可见，则触发开始游戏
        if (start_button_->isVisible()) {
            emit start_game();
        }
    } else if (event->key() == Qt::Key_Escape) {
        emit back_to_menu();
    } else if (event->key() == Qt::Key_Tab) {
        if (!confirm_button_->isVisible() && !start_button_->isVisible()) {
            current_player_selecting_ = 1 - current_player_selecting_;

            if (current_player_selecting_ == 0) {
                player_labels_[1]->setVisible(false);
                player_labels_[0]->setVisible(true);

                for (int i = 0; i < CHARACTER_COUNT; i++) {
                    character_boxes_[0][i]->setVisible(true);
                    character_names_[0][i]->setVisible(true);
                    character_boxes_[1][i]->setVisible(false);
                    character_names_[1][i]->setVisible(false);
                }
            } else {
                player_labels_[0]->setVisible(false);
                player_labels_[1]->setVisible(true);

                for (int i = 0; i < CHARACTER_COUNT; i++) {
                    character_boxes_[1][i]->setVisible(true);
                    character_names_[1][i]->setVisible(true);
                    character_boxes_[0][i]->setVisible(false);
                    character_names_[0][i]->setVisible(false);
                }
            }
        }
    } else if (event->key() == Qt::Key_Left) {
        selected_characters_[current_player_selecting_] =
            (selected_characters_[current_player_selecting_] + CHARACTER_COUNT - 1) % CHARACTER_COUNT;

        for (int i = 0; i < CHARACTER_COUNT; i++) {
            if (i == selected_characters_[current_player_selecting_]) {
                character_boxes_[current_player_selecting_][i]->setBrush(
                    QBrush(characters_[i].color.lighter(150)));
            } else {
                character_boxes_[current_player_selecting_][i]->setBrush(
                    QBrush(characters_[i].color));
            }
        }

        // 玩家选择角色后显示确认按钮
        confirm_button_->setVisible(true);
        confirm_text_->setVisible(true);

        qreal button_width = ConfigManager::getInstance().getButtonSize().width();
        qreal button_height = ConfigManager::getInstance().getButtonSize().height();
        qreal text_x = confirm_button_->x() + (button_width - confirm_text_->boundingRect().width()) / 2;
        qreal text_y = confirm_button_->y() + (button_height - confirm_text_->boundingRect().height()) / 2;
        confirm_text_->setPos(text_x, text_y);
    } else if (event->key() == Qt::Key_Right) {
        selected_characters_[current_player_selecting_] =
            (selected_characters_[current_player_selecting_] + 1) % CHARACTER_COUNT;

        for (int i = 0; i < CHARACTER_COUNT; i++) {
            if (i == selected_characters_[current_player_selecting_]) {
                character_boxes_[current_player_selecting_][i]->setBrush(
                    QBrush(characters_[i].color.lighter(150)));
            } else {
                character_boxes_[current_player_selecting_][i]->setBrush(
                    QBrush(characters_[i].color));
            }
        }

        // 玩家选择角色后显示确认按钮
        confirm_button_->setVisible(true);
        confirm_text_->setVisible(true);
        qreal button_width = ConfigManager::getInstance().getButtonSize().width();
        qreal button_height = ConfigManager::getInstance().getButtonSize().height();
        qreal text_x = confirm_button_->x() + (button_width - confirm_text_->boundingRect().width()) / 2;
        qreal text_y = confirm_button_->y() + (button_height - confirm_text_->boundingRect().height()) / 2;
        confirm_text_->setPos(text_x, text_y);
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void character_select_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    for (int i = 0; i < CHARACTER_COUNT; i++) {
        if (character_boxes_[current_player_selecting_][i] &&
            character_boxes_[current_player_selecting_][i]->contains(
                character_boxes_[current_player_selecting_][i]->mapFromScene(scene_pos))) {
            selected_characters_[current_player_selecting_] = i;

            for (int j = 0; j < CHARACTER_COUNT; j++) {
                if (j == selected_characters_[current_player_selecting_]) {
                    character_boxes_[current_player_selecting_][j]->setBrush(
                        QBrush(characters_[j].color.lighter(150)));
                } else {
                    character_boxes_[current_player_selecting_][j]->setBrush(
                        QBrush(characters_[j].color));
                }
            }

            // 玩家选择角色后显示确认按钮
            confirm_button_->setVisible(true);
            confirm_text_->setVisible(true);
            qreal button_width = ConfigManager::getInstance().getButtonSize().width();
            qreal button_height = ConfigManager::getInstance().getButtonSize().height();
            qreal text_x = confirm_button_->x() + (button_width - confirm_text_->boundingRect().width()) / 2;
            qreal text_y = confirm_button_->y() + (button_height - confirm_text_->boundingRect().height()) / 2;
            confirm_text_->setPos(text_x, text_y);

            event->accept();
            return;
        }
    }

    // 检查确认按钮点击事件
    if (confirm_button_ && confirm_button_->isVisible() &&
        confirm_button_->contains(confirm_button_->mapFromScene(scene_pos))) {
        if (current_player_selecting_ == 0) {
            // 玩家1确认后切换到玩家2选择界面
            current_player_selecting_ = 1;
            player_labels_[0]->setVisible(false);
            player_labels_[1]->setVisible(true);

            for (int i = 0; i < CHARACTER_COUNT; i++) {
                character_boxes_[0][i]->setVisible(false);
                character_names_[0][i]->setVisible(false);
                character_boxes_[1][i]->setVisible(true);
                character_names_[1][i]->setVisible(true);
            }

            // 隐藏确认按钮，让玩家2重新选择
            confirm_button_->setVisible(false);
            confirm_text_->setVisible(false);
        } else {
            // 玩家2确认后隐藏确认按钮并显示开始游戏按钮
            confirm_button_->setVisible(false);
            confirm_text_->setVisible(false);
            start_button_->setVisible(true);
            start_text_->setVisible(true);
        }
        event->accept();
        return;
    }

    // 检查开始游戏按钮点击事件
    if (start_button_ && start_button_->isVisible() &&
        start_button_->contains(start_button_->mapFromScene(scene_pos))) {
        emit start_game();
        event->accept();
        return;
    }

    if (back_button_ && back_button_->contains(back_button_->mapFromScene(scene_pos))) {
        emit back_to_menu();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void character_select_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    ConfigManager& config = ConfigManager::getInstance();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor buttonColor = config.getButtonColor();

    QPointF scene_pos = event->scenePos();

    if (start_button_) {
        if (start_button_->contains(start_button_->mapFromScene(scene_pos))) {
            start_button_->setBrush(QBrush(buttonHoverColor));
        } else {
            start_button_->setBrush(QBrush(buttonColor));
        }
    }

    if (back_button_) {
        if (back_button_->contains(back_button_->mapFromScene(scene_pos))) {
            back_button_->setBrush(QBrush(buttonHoverColor));
        } else {
            back_button_->setBrush(QBrush(buttonColor));
        }
    }

    QGraphicsScene::mouseMoveEvent(event);
}