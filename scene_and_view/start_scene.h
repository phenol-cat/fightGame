//
// Created by shu18 on 25-10-21.
//
#ifndef START_SCENE_H
#define START_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>  // 新增

class start_scene : public QGraphicsScene {
    Q_OBJECT

public:
    start_scene(QObject *parent = nullptr);

    ~start_scene();

signals:
    void start_game();

    void exit_game();

protected:
    void keyPressEvent(QKeyEvent *event) override;

    void mousePressEvent(QGraphicsSceneMouseEvent *event) override; // 新增
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override; // 新增

private:
    void init_ui();

    void create_title();

    void create_buttons();

    // UI 元素
    QGraphicsTextItem *title_text_ = nullptr;
    QGraphicsRectItem *start_button_ = nullptr;
    QGraphicsTextItem *start_text_ = nullptr;
    QGraphicsRectItem *exit_button_ = nullptr;
    QGraphicsTextItem *exit_text_ = nullptr;

    // 按钮样式
    const QColor button_color_ = QColor(70, 130, 180);
    const QColor button_hover_color_ = QColor(100, 160, 210);
    const QColor text_color_ = Qt::white;
};

#endif // START_SCENE_H
