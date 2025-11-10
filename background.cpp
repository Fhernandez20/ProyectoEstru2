#include "background.h"

Background::Background(const QPixmap& image)
    : m_src(image)
{
    setZValue(-10);
    setTransformationMode(Qt::FastTransformation);
    setPixmap(m_src);
    setOffset(0, 0);
}

void Background::setImage(const QPixmap& image) {
    m_src = image;
    setPixmap(m_src);
}

void Background::fitToRect(const QRectF& r, double bottomMarginPx)
{
    if (m_src.isNull() || r.isEmpty()) return;

    const QSize target = r.size().toSize();
    QPixmap scaled = m_src.scaled(target,
                                  Qt::KeepAspectRatioByExpanding,
                                  Qt::FastTransformation);

    setPixmap(scaled);

    const qreal x = r.x() + (r.width()  - scaled.width())  * 0.5;
    const qreal y = r.y() + (r.height() - scaled.height()) - bottomMarginPx;

    setPos(x, y);
}
