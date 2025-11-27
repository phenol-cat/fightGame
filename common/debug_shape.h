#ifndef SHAPE_ITEM_H
#define SHAPE_ITEM_H

#include <QPen>
#include <QBrush>
#include <QPainter>
#include <QGraphicsItem>
#include <QPainterPath>

class ShapeItem : public QGraphicsItem {
public:
    // 构造函数
    explicit ShapeItem(const QPainterPath &path, const QColor &color = Qt::red)
        : shape_path_(path), color_(color) {}

    // 边界矩形
    QRectF boundingRect() const override {
        return shape_path_.boundingRect(); // 返回路径包围盒
    }

    // 绘制方法
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override {
        // 设置画笔和画刷
        //painter->setPen(QPen(color_, 2));
        //painter->setBrush(QBrush(color_.lighter(150)));

        // 绘制路径
        //painter->drawPath(shape_path_);
    }

private:
    QPainterPath shape_path_;  // 形状路径
    QColor color_;             // 颜色
};

#endif