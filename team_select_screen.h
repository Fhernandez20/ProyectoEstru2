#pragma once
#include "screen.h"

#include <QPointer>
#include <QGraphicsTextItem>
#include <QGraphicsRectItem>

class GameScene;
class GameView;
class Background;
class Robot;

class TeamSelectScreen : public Screen {
    Q_OBJECT
public:
    explicit TeamSelectScreen(QObject* parent=nullptr);
    ~TeamSelectScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

signals:
    void teamChosen(bool playerIsRationalist);

protected:
    void onKeyPress(int key) override;
    void onKeyRelease(int) override {}

private:
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;

    QPointer<Robot> m_left;
    QPointer<Robot> m_right;

    QGraphicsTextItem* m_title   = nullptr;
    QGraphicsTextItem* m_hint    = nullptr;
    QGraphicsTextItem* m_leftLbl = nullptr;
    QGraphicsTextItem* m_rightLbl= nullptr;

    QGraphicsRectItem* m_leftBox  = nullptr;
    QGraphicsRectItem* m_rightBox = nullptr;

    bool m_selectRight = false;

    void buildUI();
    void layoutAll();
    void updateSelectionBox();
};
