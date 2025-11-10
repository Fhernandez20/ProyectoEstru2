#include "gameview.h"
#include <QPainter>
#include <QResizeEvent>

GameView::GameView(QWidget* parent)
    : QGraphicsView(parent)
{
    setRenderHint(QPainter::SmoothPixmapTransform, false);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);


    setFocusPolicy(Qt::StrongFocus);
    setInteractive(true);
    setAttribute(Qt::WA_InputMethodEnabled, true);

    setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
    setCacheMode(QGraphicsView::CacheBackground);
}

void GameView::resizeEvent(QResizeEvent* e)
{
    QGraphicsView::resizeEvent(e);
}
