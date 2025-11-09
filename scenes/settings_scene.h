#ifndef SETTINGS_SCENE_H
#define SETTINGS_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>
#include "../common/game_constants.h"

class settings_scene : public QGraphicsScene {
    Q_OBJECT

public:
    settings_scene(QObject *parent = nullptr);
    ~settings_scene() override;

    signals:
        void back_to_menu();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void init_ui();
    void create_title();
    void create_buttons();

    QGraphicsTextItem *title_text_ = nullptr;
    QGraphicsRectItem *back_button_ = nullptr;
    QGraphicsTextItem *back_text_ = nullptr;

    static constexpr qreal BUTTON_WIDTH = GameConstants::UI_BUTTON_WIDTH;
    static constexpr qreal BUTTON_HEIGHT = GameConstants::UI_BUTTON_HEIGHT;
    static constexpr qreal BUTTON_SPACING = GameConstants::UI_BUTTON_SPACING;
};

#endif