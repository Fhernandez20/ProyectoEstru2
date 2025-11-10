#pragma once
#include <QGraphicsScene>
#include <QTimer>
#include <QGraphicsTextItem>
#include "game_theme.h"



class GameScene : public QGraphicsScene {
    Q_OBJECT
public:
    explicit GameScene(QObject* parent=nullptr);
    QGraphicsTextItem* m_hintText = nullptr;

    QTimer* ticker() { return &m_timer; }
    void showHintText(const QString& text, const QPointF& pos);
    void hideHintText();
private:
    QTimer m_timer;
};
