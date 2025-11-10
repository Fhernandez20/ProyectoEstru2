#pragma once
#include "screen.h"
#include "gamescene.h"
#include "background.h"
#include "robot.h"
#include "game_theme.h"
#include "invader.h"

#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QQueue>

class LevelCienciaScreen : public Screen {
    Q_OBJECT
public:
    explicit LevelCienciaScreen(QObject* parent=nullptr);
    ~LevelCienciaScreen() override;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override {}

private:
    struct Question { QString text; QStringList options; int correct; };

    // Mundo
    GameScene*  m_scene = nullptr;
    Background* m_bg    = nullptr;

    // Jugador fijo
    Robot*  m_robot   = nullptr;

    // Enemigo que se acerca
    Invader* m_invader = nullptr;

    // HUD
    QGraphicsRectItem* m_qBG = nullptr;
    QGraphicsTextItem* m_qTxt = nullptr;
    QGraphicsTextItem* m_feedbackTxt = nullptr;
    QGraphicsRectItem* m_resultBG = nullptr;
    QGraphicsTextItem* m_resultTxt = nullptr;

    // Instrucciones
    bool m_showingInstructions = false;
    QGraphicsRectItem* m_instrBG = nullptr;
    QGraphicsTextItem* m_instrTxt = nullptr;

    // Estado de preguntas
    QQueue<Question> m_queue;
    Question         m_current;
    bool             m_hasCurrent = false;
    int              m_totalQuestions = 0;
    int              m_correctThisRun = 0;

    // Estado general
    bool m_inQuestion = false;
    bool m_gameOver = false;
    bool m_awardedLife = false;

    // Ayudas
    void setupQuestions();
    void placeRobot();
    void placeInvader();
    void showInstructions();
    void hideInstructions();
    void askQuestion();
    void clearQuestionHUD();
    void handleAnswer(int optIdx);
    void showFeedback(bool correct);
    void endGame(bool won);
signals:
    void quizFinished(int correctCount);
};
