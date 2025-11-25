#include "main_menu.h"
#include "../common/settings_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>

main_menu::main_menu(QObject *parent)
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

main_menu::~main_menu() {
}

void main_menu::init_ui() {
    create_title();
    create_buttons();
}

void main_menu::create_title() {
    title_text_ = new QGraphicsTextItem("癫狂动物城");
    title_text_->setFont(ConfigManager::getTitleFont());

    // Create gradient text color effect
    QLinearGradient text_gradient(0, 0, 0, title_text_->boundingRect().height());
    text_gradient.setColorAt(0, QColor(255, 215, 100));    // Gold at top
    text_gradient.setColorAt(0.5, QColor(255, 180, 50));   // Orange-gold middle
    text_gradient.setColorAt(1, QColor(255, 140, 0));      // Deep orange at bottom

    title_text_->setDefaultTextColor(QColor(255, 215, 100));

    // Add drop shadow effect for depth
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(25);
    shadow->setColor(QColor(255, 165, 0, 180));  // Orange glow
    shadow->setOffset(0, 4);
    title_text_->setGraphicsEffect(shadow);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y - 20;  // Slightly higher
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void main_menu::create_buttons() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();
    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal start_y = GameConstants::UI_BUTTON_START_Y;

    QFont button_font = ConfigManager::getButtonFont();

    // Helper lambda to create styled button with gradient
    auto create_styled_button = [&](qreal y_pos) -> QGraphicsRectItem* {
        QGraphicsRectItem* button = new QGraphicsRectItem(0, 0, button_width, button_height);

        // Create vertical gradient for button
        QLinearGradient gradient(0, y_pos, 0, y_pos + button_height);
        gradient.setColorAt(0, QColor(80, 120, 200));      // Lighter blue top
        gradient.setColorAt(0.5, QColor(60, 100, 180));    // Mid blue
        gradient.setColorAt(1, QColor(40, 80, 160));       // Darker blue bottom

        button->setBrush(QBrush(gradient));
        button->setPen(QPen(QColor(100, 140, 220), 3));    // Bright border
        button->setFlag(QGraphicsItem::ItemIsSelectable, true);

        // Add shadow effect
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
        shadow->setBlurRadius(15);
        shadow->setColor(QColor(0, 0, 0, 120));
        shadow->setOffset(0, 5);
        button->setGraphicsEffect(shadow);

        return button;
    };

    // Create Start Game button
    start_button_ = create_styled_button(start_y);
    start_button_->setPos(buttons_x, start_y);

    start_text_ = new QGraphicsTextItem("开始游戏");
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(QColor(255, 255, 255));

    qreal text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    addItem(start_button_);
    addItem(start_text_);

    // Create Settings button
    qreal settings_y = start_y + button_height + BUTTON_SPACING;
    settings_button_ = create_styled_button(settings_y);
    settings_button_->setPos(buttons_x, settings_y);

    settings_text_ = new QGraphicsTextItem("设置");
    settings_text_->setFont(button_font);
    settings_text_->setDefaultTextColor(QColor(255, 255, 255));

    text_x = buttons_x + (button_width - settings_text_->boundingRect().width()) / 2;
    text_y = settings_y + (button_height - settings_text_->boundingRect().height()) / 2;
    settings_text_->setPos(text_x, text_y);

    addItem(settings_button_);
    addItem(settings_text_);

    // Create Exit button
    qreal exit_y = settings_y + button_height + BUTTON_SPACING;
    exit_button_ = create_styled_button(exit_y);
    exit_button_->setPos(buttons_x, exit_y);

    exit_text_ = new QGraphicsTextItem("退出游戏");
    exit_text_->setFont(button_font);
    exit_text_->setDefaultTextColor(QColor(255, 255, 255));

    text_x = buttons_x + (button_width - exit_text_->boundingRect().width()) / 2;
    text_y = exit_y + (button_height - exit_text_->boundingRect().height()) / 2;
    exit_text_->setPos(text_x, text_y);

    addItem(exit_button_);
    addItem(exit_text_);
}

void main_menu::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        emit start_game();
    } else if (event->key() == Qt::Key_Escape) {
        emit exit_game();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void main_menu::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    if (start_button_ && start_button_->contains(start_button_->mapFromScene(scene_pos))) {
        emit start_game();
        event->accept();
        return;
    }

    if (settings_button_ && settings_button_->contains(settings_button_->mapFromScene(scene_pos))) {
        emit settings_game();
        event->accept();
        return;
    }

    if (exit_button_ && exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
        emit exit_game();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void main_menu::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    // Helper lambda to create gradient for button state
    auto create_gradient = [](qreal y_pos, qreal height, bool hovered) -> QLinearGradient {
        QLinearGradient gradient(0, y_pos, 0, y_pos + height);
        if (hovered) {
            // Brighter, more vibrant colors on hover
            gradient.setColorAt(0, QColor(110, 160, 240));     // Bright blue top
            gradient.setColorAt(0.5, QColor(90, 140, 220));    // Bright mid blue
            gradient.setColorAt(1, QColor(70, 120, 200));      // Bright blue bottom
        } else {
            // Normal state
            gradient.setColorAt(0, QColor(80, 120, 200));      // Lighter blue top
            gradient.setColorAt(0.5, QColor(60, 100, 180));    // Mid blue
            gradient.setColorAt(1, QColor(40, 80, 160));       // Darker blue bottom
        }
        return gradient;
    };

    // Update start button
    if (start_button_) {
        bool is_hovered = start_button_->contains(start_button_->mapFromScene(scene_pos));
        QRectF rect = start_button_->rect();
        qreal y_pos = start_button_->pos().y();
        start_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        start_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    // Update settings button
    if (settings_button_) {
        bool is_hovered = settings_button_->contains(settings_button_->mapFromScene(scene_pos));
        QRectF rect = settings_button_->rect();
        qreal y_pos = settings_button_->pos().y();
        settings_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        settings_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    // Update exit button
    if (exit_button_) {
        bool is_hovered = exit_button_->contains(exit_button_->mapFromScene(scene_pos));
        QRectF rect = exit_button_->rect();
        qreal y_pos = exit_button_->pos().y();
        exit_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        exit_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    QGraphicsScene::mouseMoveEvent(event);
}