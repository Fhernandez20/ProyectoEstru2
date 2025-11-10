#pragma once
#include <QGraphicsView>

class GameView : public QGraphicsView {
    Q_OBJECT
public:
    explicit GameView(QWidget* parent=nullptr);

protected:
    void resizeEvent(QResizeEvent* e) override;
};
