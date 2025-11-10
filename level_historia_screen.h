#pragma once
#include "screen.h"
#include "gamescene.h"
#include "background.h"
#include "spaceship.h"
#include "game_theme.h"

#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QSet>
#include <QQueue>
#include <QVector>

class ScrapItem : public QGraphicsPixmapItem {
public:
    int answerIndex = -1;
    explicit ScrapItem(const QPixmap& px, QGraphicsItem* parent=nullptr)
        : QGraphicsPixmapItem(px, parent) {
        setZValue(60);
        setOffset(-px.width()/2.0, -px.height()/2.0);
    }
};

class LevelHistoriaScreen : public Screen {
    Q_OBJECT
public:
    explicit LevelHistoriaScreen(QObject* parent=nullptr);
    ~LevelHistoriaScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override {}
    void onResize(const QSize& viewSize) override;
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private:
    struct Question { QString text; QStringList opts; int correct; };

    // Mundo
    GameScene*  m_scene = nullptr;
    Background* m_bg    = nullptr;

    // Player
    Spaceship*  m_ship  = nullptr;
    QSet<int>   m_keys;
    qreal       m_speed = 4.0;

    // Preguntas (cola)
    QQueue<Question> m_q;
    int  m_total = 0;
    int  m_correct = 0;
    bool m_inQuestion = false;
    bool m_gameOver   = false;
    bool m_awardedLife = false;

    // Scraps: 4 sprites fijos
    QVector<QPixmap> m_pxScraps;
    QList<ScrapItem*> m_scraps;

    // HUD
    QGraphicsRectItem* m_qBG = nullptr;
    QGraphicsTextItem* m_qTxt = nullptr;
    QGraphicsTextItem* m_feedback = nullptr;
    QGraphicsRectItem* m_resultBG = nullptr;
    QGraphicsTextItem* m_resultTxt = nullptr;

    // Instrucciones
    bool m_showingInstr = false;
    QGraphicsRectItem* m_instrBG = nullptr;
    QGraphicsTextItem* m_instrTxt = nullptr;

    // Ticker local
    QTimer m_tick;

    // Helpers
    void setupQuestions();
    void showInstructions();
    void hideInstructions();
    void placeShip();
    void tick();
    void spawnScrapsForCurrentQuestion();
    void clearScraps();
    void presentQuestion();
    void clearQuestionHUD();
    void chooseAnswer(int optIdx);
    void showFeedback(bool ok);
    void endGame(bool won);

signals:
    void quizFinished(int correctCount);
};
