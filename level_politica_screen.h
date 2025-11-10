#pragma once
#include "screen.h"
#include "gamescene.h"
#include "background.h"
#include "robot.h"
#include "game_theme.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QSet>
#include <QTimer>
#include <QQueue>
#include <QStringList>

class LevelPoliticaScreen : public Screen {
    Q_OBJECT
public:
    explicit LevelPoliticaScreen(QObject* parent=nullptr);
    ~LevelPoliticaScreen() override;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private slots:
    void tick();
    void spawnMeteor();

private:
    // Mundo
    GameScene*  m_scene = nullptr;
    Background* m_bg    = nullptr;

    // Jugador
    Robot*    m_robot = nullptr;
    QSet<int> m_keys;

    // Meteoritos
    struct Meteor : public QGraphicsPixmapItem {
        double vx=0.0, vy=3.0;
        explicit Meteor(const QPixmap& px) {
            setPixmap(px);
            setOffset(-px.width()/2.0, -px.height()/2.0);
            setZValue(40);
        }
    };
    QVector<Meteor*> m_meteors;
    QTimer  m_spawn;
    QTimer  m_timer;
    QPixmap m_pxMeteor;

    // Preguntas (cola)
    struct Question { QString text; QStringList options; int correct=-1; };
    QQueue<Question> m_queue;
    Question         m_current;
    int  m_totalQuestions = 0;

    // Progreso
    int  m_score  = 0;
    int  m_correctThisRun = 0;
    bool m_awardedLife    = false;
    bool m_inQuestion     = false;

    // HUD Pregunta
    QGraphicsRectItem* m_qBG  = nullptr;
    QGraphicsTextItem* m_qTxt = nullptr;

    // Feedback “Correcta/Incorrecta”
    QGraphicsTextItem* m_feedbackTxt = nullptr;

    // Resultado final
    bool m_gameOver = false;
    bool m_won      = false;
    QGraphicsRectItem* m_resultBG = nullptr;
    QGraphicsTextItem* m_resultTxt = nullptr;

    // Instrucciones
    bool m_showingInstructions = false;
    QGraphicsRectItem* m_instrBG  = nullptr;
    QGraphicsTextItem* m_instrTxt = nullptr;

    // Helpers
    void setupQuestions();
    void askQuestion();
    void clearQuestionHUD();
    void handleAnswer(int optIdx);
    void startQuestionPhase();

    // Colocación y movimiento
    void placeRobotOnGround();

    // Feedback & resultados
    void showFeedback(bool correct);
    void endGame(bool won);

    // Utilería
    void showInstructions();
    void hideInstructions();

    // Limpieza meteoritos
    void clearAllMeteors();
signals:
    void quizFinished(int correctCount);
};
