#include "settings.h"
#include "../common/settings_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>
#include <QPixmap>

// 构造函数和析构函数
settings::settings(QObject *parent)
    : QGraphicsScene(parent) {
    setSceneRect(0, 0, GameConstants::UI_SCENE_WIDTH, GameConstants::UI_SCENE_HEIGHT);

    // 使用与主菜单相同的背景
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

settings::~settings() {
}

// 初始化函数
void settings::init_ui() {
    create_title();
    create_buttons();
}

// UI 创建函数
void settings::create_title() {
    title_text_ = new QGraphicsTextItem("游戏设置");
    title_text_->setFont(ConfigManager::getTitleFont());

    // 创建渐变文字颜色效果
    QLinearGradient text_gradient(0, 0, 0, title_text_->boundingRect().height());
    text_gradient.setColorAt(0, QColor(100, 200, 255));    // 亮蓝色顶部
    text_gradient.setColorAt(0.5, QColor(80, 180, 240));   // 中蓝色
    text_gradient.setColorAt(1, QColor(60, 160, 220));     // 深蓝色底部

    title_text_->setDefaultTextColor(QColor(100, 200, 255));

    // 添加阴影效果增加深度
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(25);
    shadow->setColor(QColor(80, 150, 255, 180));  // 蓝色光晕
    shadow->setOffset(0, 4);
    title_text_->setGraphicsEffect(shadow);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y - 20;  // 稍微高一点
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void settings::create_buttons() {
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
        gradient.setColorAt(0, QColor(80, 120, 200));      // 顶部浅蓝
        gradient.setColorAt(0.5, QColor(60, 100, 180));    // 中部蓝色
        gradient.setColorAt(1, QColor(40, 80, 160));       // 底部深蓝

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

    // 创建查看按键介绍按钮
    key_help_button_ = create_styled_button(start_y);
    key_help_button_->setPos(buttons_x, start_y);

    key_help_text_ = new QGraphicsTextItem("查看按键介绍");
    key_help_text_->setFont(button_font);
    key_help_text_->setDefaultTextColor(QColor(255, 255, 255));

    qreal text_x = buttons_x + (button_width - key_help_text_->boundingRect().width()) / 2;
    qreal text_y = start_y + (button_height - key_help_text_->boundingRect().height()) / 2;
    key_help_text_->setPos(text_x, text_y);

    addItem(key_help_button_);
    addItem(key_help_text_);

    // 创建返回主菜单按钮
    qreal back_y = start_y + button_height + BUTTON_SPACING;
    back_button_ = create_styled_button(back_y);
    back_button_->setPos(buttons_x, back_y);

    back_text_ = new QGraphicsTextItem("返回主菜单");
    back_text_->setFont(button_font);
    back_text_->setDefaultTextColor(QColor(255, 255, 255));

    text_x = buttons_x + (button_width - back_text_->boundingRect().width()) / 2;
    text_y = back_y + (button_height - back_text_->boundingRect().height()) / 2;
    back_text_->setPos(text_x, text_y);

    addItem(back_button_);
    addItem(back_text_);
}

// 事件处理函数
void settings::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        emit back_to_menu();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void settings::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    if (key_help_button_ && key_help_button_->contains(key_help_button_->mapFromScene(scene_pos))) {
        emit show_key_help();  // 发射显示按键介绍信号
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

void settings::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    // 创建按钮状态的渐变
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

    // 更新按键介绍按钮
    if (key_help_button_) {
        bool is_hovered = key_help_button_->contains(key_help_button_->mapFromScene(scene_pos));
        QRectF rect = key_help_button_->rect();
        qreal y_pos = key_help_button_->pos().y();
        key_help_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        key_help_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    // 更新返回按钮
    if (back_button_) {
        bool is_hovered = back_button_->contains(back_button_->mapFromScene(scene_pos));
        QRectF rect = back_button_->rect();
        qreal y_pos = back_button_->pos().y();
        back_button_->setBrush(QBrush(create_gradient(y_pos, rect.height(), is_hovered)));
        back_button_->setPen(QPen(is_hovered ? QColor(140, 180, 255) : QColor(100, 140, 220), 3));
    }

    QGraphicsScene::mouseMoveEvent(event);
}