#include "key_help_scene.h"
#include "../common/settings_manager.h"
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QDebug>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>
#include <QPixmap>

// 构造函数和析构函数
key_help_scene::key_help_scene(QObject *parent)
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

key_help_scene::~key_help_scene() {
}

// 初始化函数
void key_help_scene::init_ui() {
    create_title();
    create_key_help_image();
    create_back_button();
}

// UI 创建函数
void key_help_scene::create_title() {
    title_text_ = new QGraphicsTextItem("按键介绍");
    title_text_->setFont(ConfigManager::getTitleFont());

    // 创建渐变文字颜色效果
    QLinearGradient text_gradient(0, 0, 0, title_text_->boundingRect().height());
    text_gradient.setColorAt(0, QColor(255, 200, 100));    // 金色顶部
    text_gradient.setColorAt(0.5, QColor(255, 180, 60));   // 橙金色
    text_gradient.setColorAt(1, QColor(255, 160, 40));     // 深橙色底部

    title_text_->setDefaultTextColor(QColor(255, 200, 100));

    // 添加阴影效果增加深度
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(25);
    shadow->setColor(QColor(255, 165, 0, 180));  // 橙色光晕
    shadow->setOffset(0, 4);
    title_text_->setGraphicsEffect(shadow);

    qreal title_x = (sceneRect().width() - title_text_->boundingRect().width()) / 2;
    qreal title_y = GameConstants::UI_TITLE_Y - 20;
    title_text_->setPos(title_x, title_y);

    addItem(title_text_);
}

void key_help_scene::create_key_help_image() {
    // 加载按键介绍图片
    QPixmap keyHelpPixmap(":/key_help/0.png"); // 假设图片路径
    
    if (!keyHelpPixmap.isNull()) {
        // 缩放图片以适应场景（留一些边距）
        qreal max_width = GameConstants::UI_SCENE_WIDTH * 0.8;
        qreal max_height = GameConstants::UI_SCENE_HEIGHT * 0.6;
        
        QPixmap scaledPixmap = keyHelpPixmap.scaled(
            max_width, max_height, 
            Qt::KeepAspectRatio, 
            Qt::SmoothTransformation
        );

        key_help_image_ = new QGraphicsPixmapItem(scaledPixmap);
        
        // 居中显示图片
        qreal image_x = (sceneRect().width() - scaledPixmap.width()) / 2;
        qreal image_y = GameConstants::UI_TITLE_Y + 80; // 标题下方
        
        key_help_image_->setPos(image_x, image_y);
        
        // 添加阴影效果
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
        shadow->setBlurRadius(20);
        shadow->setColor(QColor(0, 0, 0, 150));
        shadow->setOffset(0, 8);
        key_help_image_->setGraphicsEffect(shadow);
        
        addItem(key_help_image_);
    }
}

void key_help_scene::create_back_button() {
    ConfigManager& config = ConfigManager::getInstance();
    QSize buttonSize = config.getButtonSize();

    qreal button_width = buttonSize.width();
    qreal button_height = buttonSize.height();
    qreal buttons_x = (sceneRect().width() - button_width) / 2;
    qreal back_y = GameConstants::UI_SCENE_HEIGHT - button_height - 50; // 底部位置

    QFont button_font = ConfigManager::getButtonFont();

    // 创建返回按钮
    back_button_ = new QGraphicsRectItem(0, 0, button_width, button_height);

    // 创建垂直渐变按钮
    QLinearGradient gradient(0, back_y, 0, back_y + button_height);
    gradient.setColorAt(0, QColor(80, 120, 200));      // 顶部浅蓝
    gradient.setColorAt(0.5, QColor(60, 100, 180));    // 中部蓝色
    gradient.setColorAt(1, QColor(40, 80, 160));       // 底部深蓝

    back_button_->setBrush(QBrush(gradient));
    back_button_->setPen(QPen(QColor(100, 140, 220), 3));    // 亮色边框
    back_button_->setFlag(QGraphicsItem::ItemIsSelectable, true);

    // 添加阴影效果
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 120));
    shadow->setOffset(0, 5);
    back_button_->setGraphicsEffect(shadow);

    back_button_->setPos(buttons_x, back_y);

    back_text_ = new QGraphicsTextItem("返回设置");
    back_text_->setFont(button_font);
    back_text_->setDefaultTextColor(QColor(255, 255, 255));

    qreal text_x = buttons_x + (button_width - back_text_->boundingRect().width()) / 2;
    qreal text_y = back_y + (button_height - back_text_->boundingRect().height()) / 2;
    back_text_->setPos(text_x, text_y);

    addItem(back_button_);
    addItem(back_text_);
}

// 事件处理函数
void key_help_scene::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        emit back_to_settings();
    } else {
        QGraphicsScene::keyPressEvent(event);
    }
}

void key_help_scene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QPointF scene_pos = event->scenePos();

    if (back_button_ && back_button_->contains(back_button_->mapFromScene(scene_pos))) {
        emit back_to_settings();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void key_help_scene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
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