#ifndef KEY_HELP_SCENE_H
#define KEY_HELP_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QGraphicsPixmapItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>
#include "../common/game_config.h"

class key_help_scene : public QGraphicsScene {
    Q_OBJECT

public:
    key_help_scene(QObject *parent = nullptr);
    ~key_help_scene() override;

    signals:
        void back_to_settings();  // 返回设置界面信号

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    // 初始化函数
    void init_ui();

    // UI 创建函数
    void create_title();
    void create_key_help_image();
    void create_back_button();

    // UI 元素
    QGraphicsTextItem *title_text_ = nullptr;
    QGraphicsPixmapItem *key_help_image_ = nullptr;
    QGraphicsRectItem *back_button_ = nullptr;
    QGraphicsTextItem *back_text_ = nullptr;

    // 常量
    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
};

#endif