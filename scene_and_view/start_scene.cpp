//
// Created by shu18 on 25-10-21.
//

#include "start_scene.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>

// 开始场景构造函数
start_scene::start_scene(QObject *parent)
    : QGraphicsScene(parent) {
    // 设置场景大小和背景颜色
    setSceneRect(0, 0, 1200, 700);
    setBackgroundBrush(QBrush(Qt::black));

    // 初始化用户界面
    init_ui();
}

// 开始场景析构函数
start_scene::~start_scene() {
}

// 初始化用户界面
void start_scene::init_ui() {
    create_title();    // 创建标题
    create_buttons();  // 创建按钮
}

// 创建标题文本
void start_scene::create_title() {
    // 创建标题文本项
    title_text_ = new QGraphicsTextItem("2D 格斗游戏");
    QFont title_font("Arial", 48, QFont::Bold);
    title_text_->setFont(title_font);
    title_text_->setDefaultTextColor(Qt::white);

    // 计算标题位置使其居中
    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = 150;
    title_text_->setPos(title_x, title_y);

    // 将标题添加到场景
    addItem(title_text_);
}

// 创建开始和退出按钮
void start_scene::create_buttons() {
    constexpr qreal button_width = 200.0;
    constexpr qreal button_height = 60.0;
    constexpr qreal button_spacing = 30.0;

    // 创建开始按钮
    start_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    start_button_->setBrush(QBrush(button_color_));
    start_button_->setPen(QPen(Qt::white, 2));

    // 创建开始按钮文本
    start_text_ = new QGraphicsTextItem("开始游戏");
    QFont button_font("Arial", 20, QFont::Bold);
    start_text_->setFont(button_font);
    start_text_->setDefaultTextColor(text_color_);

    // 计算按钮位置使其居中
    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal start_y = 350;

    start_button_->setPos(buttons_x, start_y);
    // 计算文本位置使其在按钮中居中
    qreal text_x = buttons_x + (button_width - start_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - start_text_->boundingRect().height()) / 2;
    start_text_->setPos(text_x, text_y);

    // 设置按钮可点击
    start_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    // 将按钮和文本添加到场景
    addItem(start_button_);
    addItem(start_text_);

    // 创建退出按钮
    exit_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);
    exit_button_->setBrush(QBrush(button_color_));
    exit_button_->setPen(QPen(Qt::white, 2));

    // 创建退出按钮文本
    exit_text_ = new QGraphicsTextItem("退出游戏");
    exit_text_->setFont(button_font);
    exit_text_->setDefaultTextColor(text_color_);

    // 计算退出按钮位置（在开始按钮下方）
    qreal exit_y = start_y + button_height + button_spacing;

    exit_button_->setPos(buttons_x, exit_y);
    text_x = buttons_x + (button_width - exit_text_->boundingRect().width()) / 2;
    text_y = exit_y + (button_height - exit_text_->boundingRect().height()) / 2;
    exit_text_->setPos(text_x, text_y);

    // 设置按钮可点击
    exit_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    // 将按钮和文本添加到场景
    addItem(exit_button_);
    addItem(exit_text_);
}

// 键盘按下事件处理
void start_scene::keyPressEvent(QKeyEvent *event) {
    // 回车键开始游戏，ESC键退出
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        emit start_game();
    } else if (event->key() == Qt::Key_Escape) {
        emit exit_game();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

// 鼠标按下事件处理
void start_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();  // 获取场景坐标

    // 检查是否点击开始按钮
    if (start_button_ && start_button_->contains(start_button_->mapFromScene(scene_pos))) {
        emit start_game();
        event->accept();
        return;
    }

    // 检查是否点击退出按钮
    if (exit_button_ && exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
        emit exit_game();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

// 鼠标移动事件处理（用于悬停效果）
void start_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();  // 获取场景坐标

    // 开始按钮悬停效果
    if (start_button_) {
        if (start_button_->contains(start_button_->mapFromScene(scene_pos))) {
            start_button_->setBrush(QBrush(button_hover_color_));  // 鼠标悬停时改变颜色
        } else {
            start_button_->setBrush(QBrush(button_color_));        // 恢复原始颜色
        }
    }

    // 退出按钮悬停效果
    if (exit_button_) {
        if (exit_button_->contains(exit_button_->mapFromScene(scene_pos))) {
            exit_button_->setBrush(QBrush(button_hover_color_));   // 鼠标悬停时改变颜色
        } else {
            exit_button_->setBrush(QBrush(button_color_));         // 恢复原始颜色
        }
    }

    QGraphicsScene::mouseMoveEvent(event);
}