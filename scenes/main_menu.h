#ifndef START_SCENE_H
#define START_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QGraphicsPathItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>
#include "../common/game_config.h"

class main_menu : public QGraphicsScene {
    Q_OBJECT

public:
    main_menu(QObject *parent = nullptr);
    ~main_menu() override;

    signals:
        void start_game();
    void exit_game();
    void settings_game();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void init_ui();
    void create_title();
    void create_buttons();

    QGraphicsTextItem *title_text_ = nullptr;
    QGraphicsRectItem *start_button_ = nullptr;
    QGraphicsTextItem *start_text_ = nullptr;
    QGraphicsRectItem *settings_button_ = nullptr;
    QGraphicsTextItem *settings_text_ = nullptr;
    QGraphicsRectItem *exit_button_ = nullptr;
    QGraphicsTextItem *exit_text_ = nullptr;

    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
    static constexpr qreal BUTTON_SPACING = GameConstants::UI_BUTTON_SPACING;
};

#endif