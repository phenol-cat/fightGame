#include "main_menu.h"
#include "../common/settings_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>

// 构造函数和析构函数
main_menu::main_menu(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);

    // 加载并设置背景图片
    QPixmap backgroundPixmap(":/backgrounds/1.png");
    if (!backgroundPixmap.isNull()) {
        // 缩放背景以适应场景
        QPixmap scaledBackground = backgroundPixmap.scaled(
            GameConstants::UI_SCENE_WIDTH,
            GameConstants::UI_SCENE_HEIGHT,
            Qt::IgnoreAspectRatio,
            Qt::SmoothTransformation
        );
        setBackgroundBrush(QBrush(scaledBackground));
    } else {
        // 如果图片加载失败，使用渐变背景作为备用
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

// 初始化函数
void main_menu::init_ui() {
    create_title();
    create_buttons();
}

// UI 创建函数
void main_menu::create_title() {
    title_text_ = new QGraphicsTextItem("癫狂动物城");
    title_text_->setFont(ConfigManager::getTitleFont());

    // 创建渐变文字颜色效果
    QLinearGradient text_gradient(0, 0, 0, title_text_->boundingRect().height());
    text_gradient.setColorAt(0, QColor(255, 215, 100));    // 顶部金色
    text_gradient.setColorAt(0.5, QColor(255, 180, 50));   // 中部橙金色
    text_gradient.setColorAt(1, QColor(255, 140, 0));      // 底部深橙色

    title_text_->setDefaultTextColor(QColor(255, 215, 100));

    // 添加阴影效果增加深度
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(25);
    shadow->setColor(QColor(255, 165, 0, 180));  // 橙色光晕
    shadow->setOffset(0, 4);
    title_text_->setGraphicsEffect(shadow);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y - 20;  // 稍微高一点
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

    // 辅助lambda函数，创建带渐变的样式化按钮
    auto create_styled_button = [&](qreal y_pos) -> QGraphicsRectItem* {
        QGraphicsRectItem* button = new QGraphicsRectItem(0, 0, button_width, button_height);

        // 为按钮创建垂直渐变
        QLinearGradient gradient(0, y_pos, 0, y_pos + button_height);
        gradient.setColorAt(0, QColor(80, 120, 200));      // 顶部浅蓝色
        gradient.setColorAt(0.5, QColor(60, 100, 180));    // 中部蓝色
        gradient.setColorAt(1, QColor(40, 80, 160));       // 底部深蓝色

        button->setBrush(QBrush(gradient));
        button->setPen(QPen(QColor(100, 140, 220), 3));    // 亮色边框
        button->setFlag(QGraphicsItem::ItemIsSelectable, true);

        // 添加阴影效果
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
        shadow->setBlurRadius(15);
        shadow->setColor(QColor(0, 0, 0, 120));
        shadow->setOffset(0, 5);
        button->setGraphicsEffect(shadow);

        return button;
    };

    // 创建开始游戏按钮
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

    // 创建设置按钮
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

    // 创建退出按钮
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

// 事件处理函数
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

    // 辅助lambda函数，为按钮状态创建渐变
    auto create_gradient = [](qreal y_pos, qreal height, bool hovered) -> QLinearGradient {
        QLinearGradient gradient(0, y_pos, 0, y_pos + height);
        if (hovered) {
            // 悬停时更亮、更鲜艳的颜色
            gradient.setColorAt(0, QColor(110, 160, 240));     // 亮蓝色顶部
            gradient.setColorAt(0.5, QColor(90, 140, 220));    // 亮中蓝色
            gradient.setColorAt(1, QColor(70, 120, 200));      // 亮蓝色底部
        } else {
            // 正常状态
            gradient.setColorAt(0, QColor(80, 120, 200));      // 浅蓝色顶部
            gradient.setColorAt(0.5, QColor(60, 100, 180));    // 中蓝色
            gradient.setColorAt(1, QColor(40, 80, 160));       // 深蓝色底部
        }
        return gradient;
    };

    // 更新开始按钮
    if (start_button_) {
        bool is_hovered = start_button_->contains(start_button_->mapFromScene(scene_pos));
        QRectF rect = start_button_->rect();
        qreal y_pos = start_button_->pos().y();
        start_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        start_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    // 更新设置按钮
    if (settings_button_) {
        bool is_hovered = settings_button_->contains(settings_button_->mapFromScene(scene_pos));
        QRectF rect = settings_button_->rect();
        qreal y_pos = settings_button_->pos().y();
        settings_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        settings_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    // 更新退出按钮
    if (exit_button_) {
        bool is_hovered = exit_button_->contains(exit_button_->mapFromScene(scene_pos));
        QRectF rect = exit_button_->rect();
        qreal y_pos = exit_button_->pos().y();
        exit_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        exit_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    QGraphicsScene::mouseMoveEvent(event);
}