#pragma once
#include "screen.h"
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QGraphicsPixmapItem>
#include <vector>
#include <limits>
#include <QQueue>


class GameScene;
class GameView;
class Background;
class Robot;
class Door;
class Spaceship;

class Level2Screen : public Screen {
    Q_OBJECT
public:
    void setLives(int lives);

    explicit Level2Screen(QObject* parent=nullptr);
    ~Level2Screen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;

    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;
    void onResize(const QSize& viewSize) override;
    void setReturnResult(int lives) { m_pendingOutcomeLives = lives; }
    void onMiniReturnedAddCycleLives(int delta);


private slots:
    void tickInput();
    void spinStep();
signals:
    void unlockPlanet(const QString& name);


private:
    // Mundo
    QPointer<GameScene>  m_scene;
    Background*          m_bg = nullptr;
    QPointer<Robot>      m_robot;
    QPointer<Spaceship>  m_ship;
    std::vector<Door*>   m_doors;
    Door* m_selectedDoor = nullptr;

    QGraphicsPixmapItem* m_roulette = nullptr;

    // Input
    QSet<int> m_keys;
    QTimer    m_input;
    bool      m_wasMoving=false;
    bool m_isNearRoulette = false;
    bool m_rouletteActive = false;

    QGraphicsRectItem*  m_ruBG  = nullptr;
    QGraphicsTextItem*  m_ruTxt = nullptr;
    QPointF             m_ruPos;

    // Lógica de “giro” por texto
    QTimer              m_spinTimer;
    QStringList         m_topics = {"Arte", "Politica", "Historia", "Ciencia"};
    QStringList         m_spinTopics;
    int                 m_spinIndex   = 0;
    int                 m_finalIndex  = -1;
    int                 m_stepsLeft   = 0;

    // helpers:
    void createRouletteUI();
    void positionRouletteUI();
    double m_bandTopY    = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();

    // --- Door interaction state ---
    Door*  m_nearDoor = nullptr;
    double m_doorInteractRadius = 90.0;

    // --- Helpers de puertas ---
    void updateDoorProximityAndHint();
    bool handleDoorInteraction();

    // (opcional) mapeo tema -> screen id
    QString topicToScreen(const QString& topic) const;
    //vidas
    int m_lives = 0;
    QPixmap m_pxLifeBar;
    QGraphicsPixmapItem* m_lifeBarItem = nullptr;
    int m_maxLives = 4;
    void rebuildLivesHUD();
    QPixmap m_roulettePx;

    // --- Botón físico para activar la pantalla ---
    QGraphicsPixmapItem* m_spinBtn = nullptr;
    bool m_isNearSpinBtn = false;

    void createSpinButton();
    void layoutSpinButton();
    QQueue<QString> m_topicQueue;

    bool m_canTravelToMap = false;
    bool m_isNearShip     = false;
    bool m_allowRoulette  = true;
    void evaluateLivesOutcome();

    // --- overlay de resultado (gana/pierde) ---
    bool m_outcomeVisible = false;
    QGraphicsRectItem* m_outRect = nullptr;
    QGraphicsTextItem* m_outText = nullptr;

    void showOutcomeOverlay(const QString& html);
    void hideOutcomeOverlay();
    bool isMovementKey(int key) const;

    int  m_pendingOutcomeLives = -1;

    static int s_cycleLivesTotal;

    void checkCycleOutcome();




};
