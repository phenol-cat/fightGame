//
// Created by shu18 on 25-10-21.
//

#ifndef START_SCENE_H
#define START_SCENE_H

#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>
#include <QKeyEvent>
#include <QGraphicsSceneMouseEvent>  // 鼠标事件支持

// 开始场景类，负责显示游戏开始界面
class start_scene : public QGraphicsScene {
    Q_OBJECT

public:
    // 构造函数
    start_scene(QObject *parent = nullptr);

    // 析构函数
    ~start_scene() override;

    signals:
        // 开始游戏信号
        void start_game();

    // 退出游戏信号
    void exit_game();

protected:
    // 键盘按下事件处理
    void keyPressEvent(QKeyEvent *event) override;

    // 鼠标按下事件处理
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    // 鼠标移动事件处理
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;

private:
    // 初始化用户界面
    void init_ui();

    // 创建标题
    void create_title();

    // 创建按钮
    void create_buttons();

    // UI 元素
    QGraphicsTextItem *title_text_ = nullptr;      // 标题文本
    QGraphicsRectItem *start_button_ = nullptr;    // 开始按钮
    QGraphicsTextItem *start_text_ = nullptr;      // 开始按钮文本
    QGraphicsRectItem *exit_button_ = nullptr;     // 退出按钮
    QGraphicsTextItem *exit_text_ = nullptr;       // 退出按钮文本

    // 按钮样式
    const QColor button_color_ = QColor(70, 130, 180);         // 按钮默认颜色
    const QColor button_hover_color_ = QColor(100, 160, 210);  // 按钮悬停颜色
    const QColor text_color_ = Qt::white;                      // 文本颜色
};

#endif