#pragma once
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QRectF>

class Background : public QGraphicsPixmapItem {
public:
    explicit Background(const QPixmap& image);

    void setImage(const QPixmap& image);

    void fitToRect(const QRectF& sceneRect, double bottomMarginPx = 0.0);

private:
    QPixmap m_src;
};
