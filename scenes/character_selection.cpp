#include "character_selection.h"
#include "../common/settings_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>

character_selection::character_selection(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);

    // Create gradient background matching main menu
    QLinearGradient gradient(0, 0, 0, GameConstants::UI_SCENE_HEIGHT);
    gradient.setColorAt(0, QColor(15, 20, 35));
    gradient.setColorAt(0.5, QColor(25, 30, 45));
    gradient.setColorAt(1, QColor(10, 15, 25));
    setBackgroundBrush(QBrush(gradient));

    init_ui();
}

character_selection::~character_selection() {
}

void character_selection::init_ui() {
    create_title();
    create_character_selection();
    create_buttons();
}

void character_selection::create_title() {
    title_text_ = new QGraphicsTextItem("选择角色");
    title_text_->setFont(ConfigManager::getTitleFont());
    title_text_->setDefaultTextColor(QColor(100, 200, 255));  // Bright blue

    // Add drop shadow effect
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(20);
    shadow->setColor(QColor(80, 150, 255, 150));
    shadow->setOffset(0, 4);
    title_text_->setGraphicsEffect(shadow);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y - 20;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void character_selection::create_character_selection() {
    QFont label_font = ConfigManager::getLabelFont();

    player_labels_[0] = new QGraphicsTextItem("玩家 1: 选择角色");
    player_labels_[0]->setFont(label_font);
    player_labels_[0]->setDefaultTextColor(QColor(150, 220, 255));  // Light blue

    player_labels_[1] = new QGraphicsTextItem("玩家 2: 选择角色");
    player_labels_[1]->setFont(label_font);
    player_labels_[1]->setDefaultTextColor(QColor(255, 150, 150));  // Light red/pink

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

    QFont name_font = ConfigManager::getSmallFont();

    for (int player = 0; player < 2; player++) {
        for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
            character_boxes_[player][i] = new QGraphicsRectItem(0, 0, CHARACTER_BOX_SIZE, CHARACTER_BOX_SIZE);
            qreal box_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING);
            character_boxes_[player][i]->setPos(box_x, start_y);

            // Enhanced border
            QPen pen(QColor(180, 180, 180), 3);
            character_boxes_[player][i]->setPen(pen);

            // Create gradient for character box background
            QLinearGradient box_gradient(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
            QColor base_color = characters_[i].color;

            if (i == selected_characters_[player]) {
                // Selected: brighter gradient with gold border
                box_gradient.setColorAt(0, base_color.lighter(150));
                box_gradient.setColorAt(1, base_color.lighter(100));
                character_boxes_[player][i]->setPen(QPen(QColor(255, 255, 100), 4));  // Gold border
            } else {
                // Normal: subtle gradient
                box_gradient.setColorAt(0, base_color.lighter(120));
                box_gradient.setColorAt(1, base_color.darker(110));
            }

            character_boxes_[player][i]->setBrush(QBrush(box_gradient));

            // Add shadow effect to boxes
            QGraphicsDropShadowEffect *box_shadow = new QGraphicsDropShadowEffect();
            box_shadow->setBlurRadius(10);
            box_shadow->setColor(QColor(0, 0, 0, 100));
            box_shadow->setOffset(0, 3);
            character_boxes_[player][i]->setGraphicsEffect(box_shadow);

            // Load and add character icon
            QString iconPath = QString(":/characters/%1/air1/0.png").arg(i);
            QPixmap iconPixmap(iconPath);
            if (!iconPixmap.isNull()) {
                // Scale icon to fit nicely in the box (leave some padding)
                qreal iconSize = CHARACTER_BOX_SIZE * 0.8;
                QPixmap scaledIcon = iconPixmap.scaled(iconSize, iconSize,
                                                       Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation);

                character_icons_[player][i] = new QGraphicsPixmapItem(scaledIcon);

                // Center the icon in the box
                qreal icon_x = box_x + (CHARACTER_BOX_SIZE - scaledIcon.width()) / 2;
                qreal icon_y = start_y + (CHARACTER_BOX_SIZE - scaledIcon.height()) / 2;
                character_icons_[player][i]->setPos(icon_x, icon_y);

                addItem(character_icons_[player][i]);
            } else {
                qDebug() << "Failed to load character icon:" << iconPath;
                character_icons_[player][i] = nullptr;
            }

            character_names_[player][i] = new QGraphicsTextItem(characters_[i].name);
            character_names_[player][i]->setFont(name_font);
            character_names_[player][i]->setDefaultTextColor(QColor(240, 240, 240));

            qreal text_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING) +
                          (CHARACTER_BOX_SIZE - character_names_[player][i]->boundingRect().width()) / 2;
            qreal text_y = start_y + CHARACTER_BOX_SIZE + 5;
            character_names_[player][i]->setPos(text_x, text_y);

            addItem(character_boxes_[player][i]);
            addItem(character_names_[player][i]);

            if (player == 1) {
                character_boxes_[player][i]->setVisible(false);
                if (character_icons_[player][i]) character_icons_[player][i]->setVisible(false);
                character_names_[player][i]->setVisible(false);
            } else {
                // Make sure player 0 icons are visible initially
                if (character_icons_[player][i]) character_icons_[player][i]->setVisible(true);
            }
        }
    }
}

void character_selection::create_buttons() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();
    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal confirm_y = GameConstants::UI_CHARACTER_CONFIRM_Y;

    QFont button_font = ConfigManager::getButtonFont();

    // Helper lambda to create styled button with gradient (matching main menu)
    auto create_styled_button = [&](qreal y_pos) -> QGraphicsRectItem* {
        QGraphicsRectItem* button = new QGraphicsRectItem(0, 0, button_width, button_height);

        QLinearGradient gradient(0, y_pos, 0, y_pos + button_height);
        gradient.setColorAt(0, QColor(80, 120, 200));
        gradient.setColorAt(0.5, QColor(60, 100, 180));
        gradient.setColorAt(1, QColor(40, 80, 160));

        button->setBrush(QBrush(gradient));
        button->setPen(QPen(QColor(100, 140, 220), 3));
        button->setFlag(QGraphicsItem::ItemIsSelectable, true);

        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
        shadow->setBlurRadius(15);
        shadow->setColor(QColor(0, 0, 0, 120));
        shadow->setOffset(0, 5);
        button->setGraphicsEffect(shadow);

        return button;
    };

    // 创建确认按钮
    confirm_button_ = create_styled_button(confirm_y);
    confirm_button_->setPos(buttons_x, confirm_y);
    confirm_button_->setVisible(true);

    confirm_text_ = new QGraphicsTextItem("确认");
    confirm_text_->setFont(button_font);
    confirm_text_->setDefaultTextColor(Qt::white);
    confirm_text_->setVisible(true);

    qreal text_x = buttons_x + (button_width - confirm_text_->boundingRect().width()) / 2;
    qreal text_y = confirm_y + (button_height - confirm_text_->boundingRect().height()) / 2;
    confirm_text_->setPos(text_x, text_y);

    addItem(confirm_button_);
    addItem(confirm_text_);

    // 创建修改选择按钮（与确认按钮同一位置）
    change_button_ = create_styled_button(confirm_y);
    change_button_->setPos(buttons_x, confirm_y);
    change_button_->setVisible(false);

    change_text_ = new QGraphicsTextItem("更换选角");
    change_text_->setFont(button_font);
    change_text_->setDefaultTextColor(Qt::white);
    change_text_->setVisible(false);

    text_x = buttons_x + (button_width - change_text_->boundingRect().width()) / 2;
    text_y = confirm_y + (button_height - change_text_->boundingRect().height()) / 2;
    change_text_->setPos(text_x, text_y);

    addItem(change_button_);
    addItem(change_text_);

    // 创建开始游戏按钮
    qreal start_y = confirm_y + button_height + BUTTON_SPACING;
    start_button_ = create_styled_button(start_y);
    start_button_->setPos(buttons_x, start_y);
    start_button_->setVisible(false);

    start_text_ = new QGraphicsTextItem("开始游戏");
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(Qt::white);
    start_text_->setVisible(false);

    text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    addItem(start_button_);
    addItem(start_text_);

    // 创建返回按钮
    qreal back_y = start_y + button_height + BUTTON_SPACING;
    back_button_ = create_styled_button(back_y);
    back_button_->setPos(buttons_x, back_y);

    back_text_ = new QGraphicsTextItem("返回");
    back_text_->setFont(button_font);
    back_text_->setDefaultTextColor(Qt::white);

    text_x = buttons_x + (button_width - back_text_->boundingRect().width()) / 2;
    text_y = back_y + (button_height - back_text_->boundingRect().height()) / 2;
    back_text_->setPos(text_x, text_y);

    addItem(back_button_);
    addItem(back_text_);
}

void character_selection::keyPressEvent(QKeyEvent *event) {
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

void character_selection::mousePressEvent(QGraphicsSceneMouseEvent *event) {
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
        qreal total_width = GameConstants::CHARACTER_COUNT * CHARACTER_BOX_SIZE + (GameConstants::CHARACTER_COUNT - 1) * CHARACTER_SPACING;
        qreal start_x = (sceneRect().width() - total_width) / 2;
        qreal start_y = GameConstants::UI_CHARACTER_BOXES_Y;

        for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
            character_boxes_[0][i]->setVisible(true);
            character_icons_[0][i]->setVisible(true);
            character_names_[0][i]->setVisible(true);
            character_boxes_[1][i]->setVisible(false);
            character_icons_[1][i]->setVisible(false);
            character_names_[1][i]->setVisible(false);

            // 更新选择框样式 with modern gradients
            qreal box_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING);

            // Update player 1 boxes
            QLinearGradient box_gradient1(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
            QColor base_color = characters_[i].color;
            if (i == selected_characters_[0]) {
                box_gradient1.setColorAt(0, base_color.lighter(180));
                box_gradient1.setColorAt(1, base_color.lighter(120));
                character_boxes_[0][i]->setPen(QPen(QColor(255, 255, 100), 4));
            } else {
                box_gradient1.setColorAt(0, base_color.lighter(130));
                box_gradient1.setColorAt(1, base_color.darker(110));
                character_boxes_[0][i]->setPen(QPen(QColor(180, 180, 180), 3));
            }
            character_boxes_[0][i]->setBrush(QBrush(box_gradient1));

            // Update player 2 boxes
            QLinearGradient box_gradient2(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
            if (i == selected_characters_[1]) {
                box_gradient2.setColorAt(0, base_color.lighter(180));
                box_gradient2.setColorAt(1, base_color.lighter(120));
                character_boxes_[1][i]->setPen(QPen(QColor(255, 255, 100), 4));
            } else {
                box_gradient2.setColorAt(0, base_color.lighter(130));
                box_gradient2.setColorAt(1, base_color.darker(110));
                character_boxes_[1][i]->setPen(QPen(QColor(180, 180, 180), 3));
            }
            character_boxes_[1][i]->setBrush(QBrush(box_gradient2));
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
void character_selection::update_player_display() {
    // 更新玩家标签显示
    player_labels_[0]->setVisible(current_player_selecting_ == 0);
    player_labels_[1]->setVisible(current_player_selecting_ == 1);

    // 更新角色选择框显示
    qreal total_width = GameConstants::CHARACTER_COUNT * CHARACTER_BOX_SIZE + (GameConstants::CHARACTER_COUNT - 1) * CHARACTER_SPACING;
    qreal start_x = (sceneRect().width() - total_width) / 2;
    qreal start_y = GameConstants::UI_CHARACTER_BOXES_Y;

    for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
        character_boxes_[0][i]->setVisible(current_player_selecting_ == 0);
        character_icons_[0][i]->setVisible(current_player_selecting_ == 0);
        character_names_[0][i]->setVisible(current_player_selecting_ == 0);
        character_boxes_[1][i]->setVisible(current_player_selecting_ == 1);
        character_icons_[1][i]->setVisible(current_player_selecting_ == 1);
        character_names_[1][i]->setVisible(current_player_selecting_ == 1);

        // 更新选择框样式 with gradients
        qreal box_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING);
        QLinearGradient box_gradient(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
        QColor base_color = characters_[i].color;

        if (i == selected_characters_[current_player_selecting_]) {
            box_gradient.setColorAt(0, base_color.lighter(180));
            box_gradient.setColorAt(1, base_color.lighter(120));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(255, 255, 100), 4));
        } else {
            box_gradient.setColorAt(0, base_color.lighter(130));
            box_gradient.setColorAt(1, base_color.darker(110));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(180, 180, 180), 3));
        }

        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(box_gradient));
    }
}

// 更新角色显示
void character_selection::update_character_display() {
    qreal total_width = GameConstants::CHARACTER_COUNT * CHARACTER_BOX_SIZE + (GameConstants::CHARACTER_COUNT - 1) * CHARACTER_SPACING;
    qreal start_x = (sceneRect().width() - total_width) / 2;
    qreal start_y = GameConstants::UI_CHARACTER_BOXES_Y;

    for (int i = 0; i < GameConstants::CHARACTER_COUNT; i++) {
        qreal box_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING);
        QLinearGradient box_gradient(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
        QColor base_color = characters_[i].color;

        if (i == selected_characters_[current_player_selecting_]) {
            // Selected: brighter gradient with gold border
            box_gradient.setColorAt(0, base_color.lighter(180));
            box_gradient.setColorAt(1, base_color.lighter(120));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(255, 255, 100), 4));
        } else {
            // Normal: darker gradient
            box_gradient.setColorAt(0, base_color.lighter(130));
            box_gradient.setColorAt(1, base_color.darker(110));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(180, 180, 180), 3));
        }

        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(box_gradient));
    }
}

// 切换到指定玩家
void character_selection::switch_to_player(int player) {
    if (player < 0 || player > 1) return;

    current_player_selecting_ = player;
    update_player_display();
}

void character_selection::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    // Helper lambda to create gradient for button state (matching main menu)
    auto create_gradient = [](qreal y_pos, qreal height, bool hovered) -> QLinearGradient {
        QLinearGradient gradient(0, y_pos, 0, y_pos + height);
        if (hovered) {
            // Brighter on hover
            gradient.setColorAt(0, QColor(110, 160, 240));
            gradient.setColorAt(0.5, QColor(90, 140, 220));
            gradient.setColorAt(1, QColor(70, 120, 200));
        } else {
            // Normal state
            gradient.setColorAt(0, QColor(80, 120, 200));
            gradient.setColorAt(0.5, QColor(60, 100, 180));
            gradient.setColorAt(1, QColor(40, 80, 160));
        }
        return gradient;
    };

    // Update all buttons with modern hover effect
    auto updateButtonHover = [&](QGraphicsRectItem* button) {
        if (button && button->isVisible()) {
            bool is_hovered = button->contains(button->mapFromScene(scene_pos));
            QRectF rect = button->rect();
            qreal y_pos = button->pos().y();
            button->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
            button->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
        }
    };

    updateButtonHover(confirm_button_);
    updateButtonHover(change_button_);
    updateButtonHover(start_button_);
    updateButtonHover(back_button_);

    QGraphicsScene::mouseMoveEvent(event);
}