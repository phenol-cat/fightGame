#include "start_scene.h"
#include "../common/config_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>

start_scene::start_scene(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);
    setBackgroundBrush(QBrush(Qt::black));

    init_ui();
}

start_scene::~start_scene() {
}

void start_scene::init_ui() {
    create_title();
    create_buttons();
}

void start_scene::create_title() {
    title_text_ = new QGraphicsTextItem("2D Fighting Game");
    QFont title_font("Arial", 48, QFont::Bold);
    title_text_->setFont(title_font);
    title_text_->setDefaultTextColor(Qt::white);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void start_scene::create_buttons() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();
    QColor buttonColor = config.getButtonColor();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor textColor = config.getTextColor();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();

    start_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    start_button_->setBrush(QBrush(buttonColor));
    start_button_->setPen(QPen(Qt::white, 2));

    start_text_ = new QGraphicsTextItem("Start Game");
    QFont button_font("Arial", 20, QFont::Bold);
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(textColor);

    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal start_y = GameConstants::UI_BUTTON_START_Y;

    start_button_->setPos(buttons_x, start_y);
    qreal text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    start_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(start_button_);
    addItem(start_text_);

    settings_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    settings_button_->setBrush(QBrush(buttonColor));
    settings_button_->setPen(QPen(Qt::white, 2));

    settings_text_ = new QGraphicsTextItem("Settings");
    settings_text_->setFont(button_font);
    settings_text_->setDefaultTextColor(textColor);

    qreal settings_y = start_y + button_height + BUTTON_SPACING;

    settings_button_->setPos(buttons_x, settings_y);
    text_x = buttons_x + (button_width - settings_text_->boundingRect().width()) / 2;
    text_y = settings_y + (button_height - settings_text_->boundingRect().height()) / 2;
    settings_text_->setPos(text_x, text_y);

    settings_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(settings_button_);
    addItem(settings_text_);

    exit_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    exit_button_->setBrush(QBrush(buttonColor));
    exit_button_->setPen(QPen(Qt::white, 2));

    exit_text_ = new QGraphicsTextItem("Exit Game");
    exit_text_->setFont(button_font);
    exit_text_->setDefaultTextColor(textColor);

    qreal exit_y = settings_y + button_height + BUTTON_SPACING;

    exit_button_->setPos(buttons_x, exit_y);
    text_x = buttons_x + (button_width - exit_text_->boundingRect().width()) / 2;
    text_y = exit_y + (button_height - exit_text_->boundingRect().height()) / 2;
    exit_text_->setPos(text_x, text_y);

    exit_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(exit_button_);
    addItem(exit_text_);
}

void start_scene::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        emit start_game();
    } else if (event->key() == Qt::Key_Escape) {
        emit exit_game();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void start_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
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

void start_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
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

    if (settings_button_) {
        if (settings_button_->contains(settings_button_->mapFromScene(scene_pos))) {
            settings_button_->setBrush(QBrush(buttonHoverColor));
        } else {
            settings_button_->setBrush(QBrush(buttonColor));
        }
    }

    if (exit_button_) {
        if (exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
            exit_button_->setBrush(QBrush(buttonHoverColor));
        } else {
            exit_button_->setBrush(QBrush(buttonColor));
        }
    }

    QGraphicsScene::mouseMoveEvent(event);
}