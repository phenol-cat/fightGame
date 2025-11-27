#ifndef SETTINGS_SCENE_H
#define SETTINGS_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>
#include "../common/game_config.h"

class settings : public QGraphicsScene {
    Q_OBJECT

public:
    settings(QObject *parent = nullptr);
    ~settings() override;

    signals:
        void back_to_menu();
    void show_key_help();  // 新增信号：显示按键介绍

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    // 初始化函数
    void init_ui();

    // UI 创建函数
    void create_title();
    void create_buttons();

    // UI 元素
    QGraphicsTextItem *title_text_ = nullptr;
    QGraphicsRectItem *back_button_ = nullptr;
    QGraphicsTextItem *back_text_ = nullptr;
    QGraphicsRectItem *key_help_button_ = nullptr;  // 新增：按键介绍按钮
    QGraphicsTextItem *key_help_text_ = nullptr;

    // 常量
    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
    static constexpr qreal BUTTON_SPACING = GameConstants::UI_BUTTON_SPACING;
};

#endif