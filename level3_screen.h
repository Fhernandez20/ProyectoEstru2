#pragma once
#include "screen.h"
#include "game_theme.h" // UiTheme (fuentes/colores/glow)

#include <QPointer>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QMediaPlayer>
#include <QAudioOutput>

class GameScene;
class GameView;
class Background;
class Robot;
class Spaceship;

class Level3Screen : public Screen {
    Q_OBJECT
public:
    explicit Level3Screen(QObject* parent=nullptr);
    ~Level3Screen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

    void setLives(int lives);

    void setRationalist(bool r) {
        m_playerTeam = r ? Team::Rationalist : Team::Empiricist;
        m_cpuTeam    = r ? Team::Empiricist  : Team::Rationalist;
        m_teamChosen = true;
    }

protected:
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private:
    // ===== Tipos =====
    enum class Team { Empiricist, Rationalist };
    int m_correctThisMini = 0;

    struct Quiz { QString q; QStringList opts; int correct; };

    QPointer<GameScene>   m_scene;
    Background*           m_bg = nullptr;
    QPointer<Robot>       m_player;
    QPointer<Robot>       m_cpu;
    QPointer<Spaceship>   m_ship;

    int                    m_lives = 0;
    QPixmap                m_pxLifeBar;
    QGraphicsPixmapItem*   m_lifeBarItem = nullptr;
    int                    m_cpuLives = 4;
    QGraphicsPixmapItem*   m_cpuLifeBarItem = nullptr;
    QGraphicsTextItem*     m_teamHudTxt  = nullptr;
    void rebuildLivesHUD();
    void rebuildCpuLivesHUD();
    void layoutHUD(const QSize& viewSize);

    // ===== Preguntas / lógica de ronda =====
    QVector<Quiz>          m_bank;
    int                    m_qIndex = -1;
    int                    m_qTotal = 8;
    int                    m_qPlayed = 0;
    bool                   m_roundActive = false;
    bool                   m_buzzOpen    = false;
    QTimer                 m_questionTimer;
    int                    m_msPerQuestion = 6000;

    // Dinámica: prioridad jugador; si falla, CPU intenta en la misma pregunta
    QTimer                 m_cpuTryTimer;
    bool                   m_playerTried = false;
    bool                   m_cpuTried    = false;
    bool                   m_hitDone     = false;

    // UI pregunta
    QGraphicsRectItem*     m_qBG  = nullptr;
    QGraphicsTextItem*     m_qTxt = nullptr;
    QGraphicsTextItem*     m_feedbackTxt = nullptr;

    // ===== Intro / Instrucciones =====
    bool                   m_showingIntro = false;
    QGraphicsRectItem*     m_introBG = nullptr;
    QGraphicsTextItem*     m_introTxt = nullptr;

    bool                   m_showingInstructions = false;
    QGraphicsRectItem*     m_instrBG = nullptr;
    QGraphicsTextItem*     m_instrTxt = nullptr;

    // ===== Estado de equipo =====
    Team                   m_playerTeam = Team::Empiricist;
    Team                   m_cpuTeam    = Team::Rationalist;
    bool                   m_teamChosen = false;

    // ===== Helpers =====
    void loadBackground();
    void buildWorld();
    void buildHUD();
    void buildQuestionUI();
    void loadBank();
    void applyTeamVisuals();

    // Flujo de juego
    void startIntro();
    void showInstructions();
    void hideInstructions();
    void startMatch();
    void startQuestion();
    void finishQuestionAdvance();
    void playerAnswer(int ans);
    void cpuTryAnswer();
    void handleKO(bool playerWon);
    void endMatch(bool playerWon);
    void showFinalResult(bool won);
    // Utilidades UI
    void repositionQuestionPanel();

    // Interacción con nave para salir
    bool nearShip() const;

    // Tiempo para ver animaciones de golpe antes de avanzar
    int m_hitAnimMs = 1100;
    // ===== Feedback de intentos =====
    bool m_playerCorrect = false;
    bool m_cpuCorrect    = false;
    int  m_betweenMs = 700;

    void refreshFeedback();
    // Resultado final (mensaje como en Política)
    bool m_gameOver = false;
    bool m_won      = false;
    QGraphicsRectItem* m_resultBG = nullptr;
    QGraphicsTextItem* m_resultTxt = nullptr;

    QMediaPlayer* m_musicPlayer = nullptr;
    QAudioOutput* m_audioOut = nullptr;

signals:
    void requestUnlockPlanet(const QString& name);
    void quizFinished(int correctInMini);

};

