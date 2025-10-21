//
// Created by shu18 on 25-10-21.
//
#include "start_scene.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>

start_scene::start_scene(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, 1200, 700);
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
    // 创建标题
    title_text_ = new QGraphicsTextItem("2D 格斗游戏");
    QFont title_font("Arial", 48, QFont::Bold);
    title_text_->setFont(title_font);
    title_text_->setDefaultTextColor(Qt::white);

    // 居中标题
    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = 150;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void start_scene::create_buttons() {
    const qreal button_width = 200.0;
    const qreal button_height = 60.0;
    const qreal button_spacing = 30.0;

    // 开始按钮
    start_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    start_button_->setBrush(QBrush(button_color_));
    start_button_->setPen(QPen(Qt::white, 2));

    start_text_ = new QGraphicsTextItem("开始游戏");
    QFont button_font("Arial", 20, QFont::Bold);
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(text_color_);

    // 居中按钮
    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal start_y = 350;

    start_button_->setPos(buttons_x, start_y);
    qreal text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    // 设置可点击
    start_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(start_button_);
    addItem(start_text_);

    // 退出按钮
    exit_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    exit_button_->setBrush(QBrush(button_color_));
    exit_button_->setPen(QPen(Qt::white, 2));

    exit_text_ = new QGraphicsTextItem("退出游戏");
    exit_text_->setFont(button_font);
    exit_text_->setDefaultTextColor(text_color_);

    qreal exit_y = start_y + button_height + button_spacing;

    exit_button_->setPos(buttons_x, exit_y);
    text_x = buttons_x + (button_width - exit_text_->boundingRect().width()) / 2;
    text_y = exit_y + (button_height - exit_text_->boundingRect().height()) / 2;
    exit_text_->setPos(text_x, text_y);

    // 设置可点击
    exit_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    addItem(exit_button_);
    addItem(exit_text_);
}

void start_scene::keyPressEvent(QKeyEvent *event) {
    // 支持回车键开始游戏，ESC键退出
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

    // 检查是否点击了开始按钮
    if (start_button_ && start_button_->contains(start_button_->mapFromScene(scene_pos))) {
        emit start_game();
        event->accept();
        return;
    }

    // 检查是否点击了退出按钮
    if (exit_button_ && exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
        emit exit_game();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void start_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    // 开始按钮悬停效果
    if (start_button_) {
        if (start_button_->contains(start_button_->mapFromScene(scene_pos))) {
            start_button_->setBrush(QBrush(button_hover_color_));
        } else {
            start_button_->setBrush(QBrush(button_color_));
        }
    }

    // 退出按钮悬停效果
    if (exit_button_) {
        if (exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
            exit_button_->setBrush(QBrush(button_hover_color_));
        } else {
            exit_button_->setBrush(QBrush(button_color_));
        }
    }

    QGraphicsScene::mouseMoveEvent(event);
}
