#include "settings_scene.h"
#include "../common/config_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>

settings_scene::settings_scene(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);
    setBackgroundBrush(QBrush(Qt::black));

    init_ui();
}

settings_scene::~settings_scene() {
}

void settings_scene::init_ui() {
    create_title();
    create_buttons();
}

void settings_scene::create_title() {
    title_text_ = new QGraphicsTextItem("Game Settings");
    QFont title_font("Arial", 48, QFont::Bold);
    title_text_->setFont(title_font);
    title_text_->setDefaultTextColor(Qt::white);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_SETTINGS_TITLE_Y;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void settings_scene::create_buttons() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();
    QColor buttonColor = config.getButtonColor();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor textColor = config.getTextColor();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();

    back_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    back_button_->setBrush(QBrush(buttonColor));
    back_button_->setPen(QPen(Qt::white, 2));

    back_text_ = new QGraphicsTextItem("Back to Main Menu");
    QFont button_font("Arial", 20, QFont::Bold);
    back_text_->setFont(button_font);
    back_text_->setDefaultTextColor(textColor);

    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal start_y = GameConstants::UI_BUTTON_START_Y;

    back_button_->setPos(buttons_x, start_y);
    qreal text_x = buttons_x + (button_width - back_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - back_text_->boundingRect().height()) / 2;
    back_text_->setPos(text_x, text_y);

    back_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(back_button_);
    addItem(back_text_);
}

void settings_scene::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        emit back_to_menu();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void settings_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    if (back_button_ && back_button_->contains(back_button_->mapFromScene(scene_pos))) {
        emit back_to_menu();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void settings_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    ConfigManager& config = ConfigManager::getInstance();
    QColor buttonHoverColor = config.getButtonHoverColor();
    QColor buttonColor = config.getButtonColor();

    QPointF scene_pos = event->scenePos();

    if (back_button_) {
        if (back_button_->contains(back_button_->mapFromScene(scene_pos))) {
            back_button_->setBrush(QBrush(buttonHoverColor));
        } else {
            back_button_->setBrush(QBrush(buttonColor));
        }
    }

    QGraphicsScene::mouseMoveEvent(event);
}