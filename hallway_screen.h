#pragma once
#include "screen.h"
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <qpoint.h>

class GameScene;
class GameView;
class Background;
class Robot;

class HallwayScreen : public Screen {
    Q_OBJECT
public:
    explicit HallwayScreen(QObject* parent=nullptr);
    ~HallwayScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private slots:
    void tickInput();

private:
    // Mundo
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;
    QPointer<Robot>     m_robot;

    // Input
    QSet<int> m_keys;
    QTimer    m_input;
    bool      m_wasMoving=false;

    void layoutWorld();

    double m_bandTopY    = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();

    QPointF m_classDoorSpot;
    QPointF m_labDoorSpot;
    double  m_labDoorRadius = 90.0;
    double  m_classDoorRadius = 90.0;
    bool    m_isNearClassDoor = false;
    bool    m_isNearLabDoor= false;

    void updateDoorHint();
};
