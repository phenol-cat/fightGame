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

    // Load and set background image
    QPixmap backgroundPixmap(":/backgrounds/1.png");
    if (!backgroundPixmap.isNull()) {
        // Scale background to fit scene
        QPixmap scaledBackground = backgroundPixmap.scaled(
            GameConstants::UI_SCENE_WIDTH,
            GameConstants::UI_SCENE_HEIGHT,
            Qt::IgnoreAspectRatio,
            Qt::SmoothTransformation
        );
        setBackgroundBrush(QBrush(scaledBackground));
    } else {
        // Fallback to gradient if image fails to load
        QLinearGradient gradient(0, 0, 0, GameConstants::UI_SCENE_HEIGHT);
        gradient.setColorAt(0, QColor(15, 20, 35));
        gradient.setColorAt(0.5, QColor(25, 30, 45));
        gradient.setColorAt(1, QColor(10, 15, 25));
        setBackgroundBrush(QBrush(gradient));
    }

    init_ui();
}

character_selection::~character_selection() {
}

void character_selection::init_ui() {
    create_title();
    create_avatar_frames();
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

void character_selection::create_avatar_frames() {
    // Avatar frame size and positions
    qreal frame_size = 220;  // Size of the avatar frame (increased)
    qreal frame_y = 120;     // Vertical position
    qreal margin = 80;       // Margin from screen edge

    QFont label_font = ConfigManager::getLabelFont();
    label_font.setPointSize(label_font.pointSize() + 4);  // Larger font
    label_font.setBold(true);

    QFont name_font = ConfigManager::getSmallFont();
    name_font.setPointSize(name_font.pointSize() + 2);

    for (int player = 0; player < 2; player++) {
        // Position: Player 1 on left, Player 2 on right
        qreal frame_x = (player == 0) ? margin : (sceneRect().width() - margin - frame_size);

        // Player color
        QColor player_color = player == 0 ? QColor(100, 180, 255) : QColor(255, 100, 150);

        // Create player label above frame
        QString label_text = QString("玩家 %1").arg(player + 1);
        avatar_labels_[player] = new QGraphicsTextItem(label_text);
        avatar_labels_[player]->setFont(label_font);
        avatar_labels_[player]->setDefaultTextColor(player_color);

        qreal label_x = frame_x + (frame_size - avatar_labels_[player]->boundingRect().width()) / 2;
        qreal label_y = frame_y - 40;
        avatar_labels_[player]->setPos(label_x, label_y);

        // Add glow effect to label
        QGraphicsDropShadowEffect *label_shadow = new QGraphicsDropShadowEffect();
        label_shadow->setBlurRadius(15);
        label_shadow->setColor(player_color);
        label_shadow->setOffset(0, 0);
        avatar_labels_[player]->setGraphicsEffect(label_shadow);

        addItem(avatar_labels_[player]);

        // Create frame border with gradient
        avatar_frames_[player] = new QGraphicsRectItem(0, 0, frame_size, frame_size);
        avatar_frames_[player]->setPos(frame_x, frame_y);

        // Set frame styling with thicker border
        QPen frame_pen(player_color, 6);
        avatar_frames_[player]->setPen(frame_pen);

        // Gradient background
        QLinearGradient frame_gradient(frame_x, frame_y, frame_x, frame_y + frame_size);
        frame_gradient.setColorAt(0, QColor(30, 35, 50, 220));
        frame_gradient.setColorAt(1, QColor(15, 20, 30, 220));
        avatar_frames_[player]->setBrush(QBrush(frame_gradient));

        // Add shadow effect to frame
        QGraphicsDropShadowEffect *frame_shadow = new QGraphicsDropShadowEffect();
        frame_shadow->setBlurRadius(25);
        frame_shadow->setColor(QColor(0, 0, 0, 180));
        frame_shadow->setOffset(0, 8);
        avatar_frames_[player]->setGraphicsEffect(frame_shadow);

        addItem(avatar_frames_[player]);

        // Load initial character avatar
        QString avatarPath = QString(":/characters/%1/air1/0.png").arg(selected_characters_[player]);
        QPixmap avatarPixmap(avatarPath);

        if (!avatarPixmap.isNull()) {
            // Scale avatar to fit frame with some padding
            qreal avatar_size = frame_size * 0.85;
            QPixmap scaledAvatar = avatarPixmap.scaled(avatar_size, avatar_size,
                                                       Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation);

            avatar_images_[player] = new QGraphicsPixmapItem(scaledAvatar);

            // Center the avatar in the frame
            qreal avatar_x = frame_x + (frame_size - scaledAvatar.width()) / 2;
            qreal avatar_y = frame_y + (frame_size - scaledAvatar.height()) / 2;
            avatar_images_[player]->setPos(avatar_x, avatar_y);
            avatar_images_[player]->setZValue(1);

            addItem(avatar_images_[player]);
        }

        // Create character name label below frame
        avatar_character_names_[player] = new QGraphicsTextItem(characters_[selected_characters_[player]].name);
        avatar_character_names_[player]->setFont(name_font);
        avatar_character_names_[player]->setDefaultTextColor(QColor(240, 240, 240));

        qreal name_x = frame_x + (frame_size - avatar_character_names_[player]->boundingRect().width()) / 2;
        qreal name_y = frame_y + frame_size + 10;
        avatar_character_names_[player]->setPos(name_x, name_y);
        avatar_character_names_[player]->setZValue(2);

        addItem(avatar_character_names_[player]);

        // Initially show only current player's frame
        if (player != current_player_selecting_) {
            avatar_frames_[player]->setVisible(false);
            avatar_labels_[player]->setVisible(false);
            avatar_character_names_[player]->setVisible(false);
            if (avatar_images_[player]) {
                avatar_images_[player]->setVisible(false);
            }
        }
    }
}

void character_selection::create_character_selection() {
    QFont label_font = ConfigManager::getLabelFont();
    label_font.setPointSize(label_font.pointSize() + 3);
    label_font.setBold(true);

    player_labels_[0] = new QGraphicsTextItem(">>> 玩家 1: 选择你的角色 <<<");
    player_labels_[0]->setFont(label_font);
    player_labels_[0]->setDefaultTextColor(QColor(100, 180, 255));

    // Add pulsing glow effect
    QGraphicsDropShadowEffect *glow1 = new QGraphicsDropShadowEffect();
    glow1->setBlurRadius(20);
    glow1->setColor(QColor(100, 180, 255));
    glow1->setOffset(0, 0);
    player_labels_[0]->setGraphicsEffect(glow1);

    player_labels_[1] = new QGraphicsTextItem(">>> 玩家 2: 选择你的角色 <<<");
    player_labels_[1]->setFont(label_font);
    player_labels_[1]->setDefaultTextColor(QColor(255, 100, 150));

    QGraphicsDropShadowEffect *glow2 = new QGraphicsDropShadowEffect();
    glow2->setBlurRadius(20);
    glow2->setColor(QColor(255, 100, 150));
    glow2->setOffset(0, 0);
    player_labels_[1]->setGraphicsEffect(glow2);

    qreal label_x = (sceneRect().width() - player_labels_[0]->boundingRect().width()) / 2;
    player_labels_[0]->setPos(label_x, GameConstants::UI_CHARACTER_LABEL_Y - 10);
    player_labels_[1]->setPos(label_x, GameConstants::UI_CHARACTER_LABEL_Y - 10);

    player_labels_[0]->setZValue(10);
    player_labels_[1]->setZValue(10);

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
                // Selected: brighter gradient with animated gold border
                box_gradient.setColorAt(0, base_color.lighter(160));
                box_gradient.setColorAt(0.5, base_color.lighter(140));
                box_gradient.setColorAt(1, base_color.lighter(110));
                character_boxes_[player][i]->setPen(QPen(QColor(255, 220, 60), 5));

                // Stronger glow for selected
                QGraphicsDropShadowEffect *selected_shadow = new QGraphicsDropShadowEffect();
                selected_shadow->setBlurRadius(25);
                selected_shadow->setColor(QColor(255, 220, 60, 200));
                selected_shadow->setOffset(0, 0);
                character_boxes_[player][i]->setGraphicsEffect(selected_shadow);
            } else {
                // Normal: subtle gradient with soft shadows
                box_gradient.setColorAt(0, base_color.lighter(130));
                box_gradient.setColorAt(0.5, base_color);
                box_gradient.setColorAt(1, base_color.darker(120));
                character_boxes_[player][i]->setPen(QPen(QColor(100, 100, 120), 3));

                // Subtle shadow for unselected
                QGraphicsDropShadowEffect *box_shadow = new QGraphicsDropShadowEffect();
                box_shadow->setBlurRadius(15);
                box_shadow->setColor(QColor(0, 0, 0, 120));
                box_shadow->setOffset(0, 5);
                character_boxes_[player][i]->setGraphicsEffect(box_shadow);
            }

            character_boxes_[player][i]->setBrush(QBrush(box_gradient));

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

                // Set z-value to ensure icon appears above the box
                character_icons_[player][i]->setZValue(1);

                addItem(character_icons_[player][i]);
            } else {
                qDebug() << "Failed to load character icon:" << iconPath;
                character_icons_[player][i] = nullptr;
            }

            character_names_[player][i] = new QGraphicsTextItem(characters_[i].name);
            QFont enhanced_name_font = name_font;
            enhanced_name_font.setBold(true);
            character_names_[player][i]->setFont(enhanced_name_font);

            // Color based on selection
            if (i == selected_characters_[player]) {
                character_names_[player][i]->setDefaultTextColor(QColor(255, 255, 200));
                // Add glow to selected name
                QGraphicsDropShadowEffect *name_glow = new QGraphicsDropShadowEffect();
                name_glow->setBlurRadius(10);
                name_glow->setColor(QColor(255, 220, 60, 180));
                name_glow->setOffset(0, 0);
                character_names_[player][i]->setGraphicsEffect(name_glow);
            } else {
                character_names_[player][i]->setDefaultTextColor(QColor(200, 200, 200));
            }

            qreal text_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING) +
                          (CHARACTER_BOX_SIZE - character_names_[player][i]->boundingRect().width()) / 2;
            qreal text_y = start_y + CHARACTER_BOX_SIZE + 8;
            character_names_[player][i]->setPos(text_x, text_y);

            // Set z-value for text to appear above everything
            character_names_[player][i]->setZValue(2);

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

                // 显示两个玩家的头像框
                for (int p = 0; p < 2; p++) {
                    if (avatar_frames_[p]) avatar_frames_[p]->setVisible(true);
                    if (avatar_images_[p]) avatar_images_[p]->setVisible(true);
                    if (avatar_labels_[p]) avatar_labels_[p]->setVisible(true);
                    if (avatar_character_names_[p]) avatar_character_names_[p]->setVisible(true);
                }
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

            // 显示两个玩家的头像框
            for (int p = 0; p < 2; p++) {
                if (avatar_frames_[p]) avatar_frames_[p]->setVisible(true);
                if (avatar_images_[p]) avatar_images_[p]->setVisible(true);
                if (avatar_labels_[p]) avatar_labels_[p]->setVisible(true);
                if (avatar_character_names_[p]) avatar_character_names_[p]->setVisible(true);
            }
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

        // 重置头像框显示
        if (avatar_frames_[0]) avatar_frames_[0]->setVisible(true);
        if (avatar_images_[0]) avatar_images_[0]->setVisible(true);
        if (avatar_labels_[0]) avatar_labels_[0]->setVisible(true);
        if (avatar_character_names_[0]) avatar_character_names_[0]->setVisible(true);
        if (avatar_frames_[1]) avatar_frames_[1]->setVisible(false);
        if (avatar_images_[1]) avatar_images_[1]->setVisible(false);
        if (avatar_labels_[1]) avatar_labels_[1]->setVisible(false);
        if (avatar_character_names_[1]) avatar_character_names_[1]->setVisible(false);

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

        // 更新选择框样式 with enhanced gradients
        qreal box_x = start_x + i * (CHARACTER_BOX_SIZE + CHARACTER_SPACING);
        QLinearGradient box_gradient(box_x, start_y, box_x, start_y + CHARACTER_BOX_SIZE);
        QColor base_color = characters_[i].color;

        if (i == selected_characters_[current_player_selecting_]) {
            // Selected: enhanced gradient
            box_gradient.setColorAt(0, base_color.lighter(160));
            box_gradient.setColorAt(0.5, base_color.lighter(140));
            box_gradient.setColorAt(1, base_color.lighter(110));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(255, 220, 60), 5));

            // Glow effect
            QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect();
            glow->setBlurRadius(25);
            glow->setColor(QColor(255, 220, 60, 200));
            glow->setOffset(0, 0);
            character_boxes_[current_player_selecting_][i]->setGraphicsEffect(glow);

            // Update name styling
            character_names_[current_player_selecting_][i]->setDefaultTextColor(QColor(255, 255, 200));
            QGraphicsDropShadowEffect *name_glow = new QGraphicsDropShadowEffect();
            name_glow->setBlurRadius(10);
            name_glow->setColor(QColor(255, 220, 60, 180));
            name_glow->setOffset(0, 0);
            character_names_[current_player_selecting_][i]->setGraphicsEffect(name_glow);
        } else {
            // Normal: subtle gradient
            box_gradient.setColorAt(0, base_color.lighter(130));
            box_gradient.setColorAt(0.5, base_color);
            box_gradient.setColorAt(1, base_color.darker(120));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(100, 100, 120), 3));

            // Subtle shadow
            QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
            shadow->setBlurRadius(15);
            shadow->setColor(QColor(0, 0, 0, 120));
            shadow->setOffset(0, 5);
            character_boxes_[current_player_selecting_][i]->setGraphicsEffect(shadow);

            // Normal name styling
            character_names_[current_player_selecting_][i]->setDefaultTextColor(QColor(200, 200, 200));
            character_names_[current_player_selecting_][i]->setGraphicsEffect(nullptr);
        }

        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(box_gradient));
    }

    // 更新头像框显示
    for (int player = 0; player < 2; player++) {
        bool visible = current_player_selecting_ == player;
        if (avatar_frames_[player]) {
            avatar_frames_[player]->setVisible(visible);
        }
        if (avatar_images_[player]) {
            avatar_images_[player]->setVisible(visible);
        }
        if (avatar_labels_[player]) {
            avatar_labels_[player]->setVisible(visible);
        }
        if (avatar_character_names_[player]) {
            avatar_character_names_[player]->setVisible(visible);
        }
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

        // 更新选择框样式
        if (i == selected_characters_[current_player_selecting_]) {
            // Selected: brighter gradient with gold border
            box_gradient.setColorAt(0, base_color.lighter(180));
            box_gradient.setColorAt(1, base_color.lighter(120));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(255, 255, 100), 4));

            // 更新名字为金色
            character_names_[current_player_selecting_][i]->setDefaultTextColor(QColor(255, 255, 200));

            // 添加金色发光效果
            QGraphicsDropShadowEffect *name_glow = new QGraphicsDropShadowEffect();
            name_glow->setBlurRadius(10);
            name_glow->setColor(QColor(255, 220, 60, 180));
            name_glow->setOffset(0, 0);
            character_names_[current_player_selecting_][i]->setGraphicsEffect(name_glow);
        } else {
            // Normal: darker gradient
            box_gradient.setColorAt(0, base_color.lighter(130));
            box_gradient.setColorAt(1, base_color.darker(110));
            character_boxes_[current_player_selecting_][i]->setPen(QPen(QColor(180, 180, 180), 3));

            // 更新名字为普通颜色
            character_names_[current_player_selecting_][i]->setDefaultTextColor(QColor(200, 200, 200));

            // 移除发光效果
            character_names_[current_player_selecting_][i]->setGraphicsEffect(nullptr);
        }

        character_boxes_[current_player_selecting_][i]->setBrush(QBrush(box_gradient));
    }

    update_avatar_frames();
}

void character_selection::update_avatar_frames() {
    qreal frame_size = 220;
    qreal frame_y = 120;
    qreal margin = 80;

    QFont name_font = ConfigManager::getSmallFont();
    name_font.setPointSize(name_font.pointSize() + 2);

    for (int player = 0; player < 2; player++) {
        if (!avatar_frames_[player]) continue;

        qreal frame_x = (player == 0) ? margin : (sceneRect().width() - margin - frame_size);

        if (avatar_images_[player]) {
            removeItem(avatar_images_[player]);
            delete avatar_images_[player];
            avatar_images_[player] = nullptr;
        }

        QString avatarPath = QString(":/characters/%1/air1/0.png").arg(selected_characters_[player]);
        QPixmap avatarPixmap(avatarPath);

        if (!avatarPixmap.isNull()) {
            qreal avatar_size = frame_size * 0.85;
            QPixmap scaledAvatar = avatarPixmap.scaled(avatar_size, avatar_size,
                                                       Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation);

            avatar_images_[player] = new QGraphicsPixmapItem(scaledAvatar);

            qreal avatar_x = frame_x + (frame_size - scaledAvatar.width()) / 2;
            qreal avatar_y = frame_y + (frame_size - scaledAvatar.height()) / 2;
            avatar_images_[player]->setPos(avatar_x, avatar_y);
            avatar_images_[player]->setZValue(1);

            addItem(avatar_images_[player]);

            avatar_images_[player]->setVisible(avatar_frames_[player]->isVisible());
        }

        if (avatar_character_names_[player]) {
            avatar_character_names_[player]->setPlainText(characters_[selected_characters_[player]].name);
            avatar_character_names_[player]->setFont(name_font);

            qreal name_x = frame_x + (frame_size - avatar_character_names_[player]->boundingRect().width()) / 2;
            qreal name_y = frame_y + frame_size + 10;
            avatar_character_names_[player]->setPos(name_x, name_y);
        }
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

    auto create_gradient = [](qreal y_pos, qreal height, bool hovered) -> QLinearGradient {
        QLinearGradient gradient(0, y_pos, 0, y_pos + height);
        if (hovered) {
            gradient.setColorAt(0, QColor(110, 160, 240));
            gradient.setColorAt(0.5, QColor(90, 140, 220));
            gradient.setColorAt(1, QColor(70, 120, 200));
        } else {
            gradient.setColorAt(0, QColor(80, 120, 200));
            gradient.setColorAt(0.5, QColor(60, 100, 180));
            gradient.setColorAt(1, QColor(40, 80, 160));
        }
        return gradient;
    };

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