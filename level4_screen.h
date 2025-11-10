// level4_screen.h
#pragma once
#include "screen.h"

#include <QPointer>
#include <QTimer>
#include <QSet>
#include <QGraphicsPixmapItem>
#include <limits>

class GameScene;
class GameView;
class Background;
class Robot;
class Spaceship;

class Level4Screen : public Screen {
    Q_OBJECT
public:
    explicit Level4Screen(QObject* parent=nullptr);
    ~Level4Screen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

    void setHasEnteredBase(bool v) { m_hasEnteredBase = v; }
    bool hasEnteredBase() const { return m_hasEnteredBase; }

signals:
    void enteredBase();

protected:
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private slots:
    void handleContinuousInput();

private:
    // Mundo
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;
    QPointer<Robot>     m_player;
    QPointer<Spaceship> m_ship;

    bool m_hasEnteredBase = false;

    QSet<int> m_keys;
    QTimer    m_inputTimer;
    bool      m_wasMoving = false;

    double m_bandTopY    = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();

    QPointF m_doorSpot;
    bool    m_isNearDoor = false;
    qreal   m_doorRadius = 60;

    // Helpers
    void buildWorld();
    void initialPlaceItems();
    void updateDoorHint();
};
