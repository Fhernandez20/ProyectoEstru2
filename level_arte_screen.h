#pragma once
#include "screen.h"
#include "spaceship.h"
#include "gamescene.h"
#include "background.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QKeyEvent>
#include <QTimer>
#include <QRandomGenerator>
#include <QPainter>
#include <QSet>
#include <QVector>
#include <QQueue>

// ---------------- Balas ----------------
class Bullet : public QGraphicsPixmapItem {
public:
    explicit Bullet(const QPointF& pos) {
        QImage img(10, 4, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 120));
        p.drawRect(0, 0, 10, 4);
        p.end();
        setPixmap(QPixmap::fromImage(img));
        setOffset(-5, -2);
        setPos(pos);
        setZValue(90);
    }
    double vx = 8.5;
};

// ---------------- Meteoritos (con texto y sombra) ----------------
class Meteor : public QGraphicsPixmapItem {
public:
    Meteor(const QPixmap& px, const QString& txt, bool correct)
        : answer(txt), isCorrect(correct) {
        setPixmap(px);
        setOffset(-px.width()/2.0, -px.height()/2.0);
        setZValue(40);

        // Sombra
        labelShadow = new QGraphicsTextItem(txt, this);
        labelShadow->setDefaultTextColor(Qt::black);
        labelShadow->setFont(QFont("Arial", 12, QFont::Bold));

        // Texto
        label = new QGraphicsTextItem(txt, this);
        label->setDefaultTextColor(Qt::white);
        label->setFont(QFont("Arial", 12, QFont::Bold));

        // Posiciones (centradas encima del meteorito)
        QRectF br = label->boundingRect();
        QPointF base(-br.width()/2.0, -px.height()/2.0 - br.height() - 6);
        label->setPos(base);
        labelShadow->setPos(base + QPointF(1,1));

        label->setZValue(41);
        labelShadow->setZValue(40.5);
    }

    QString answer;
    bool    isCorrect = false;
    double  vx = -1.6;
    double  vy =  0.0;

    QGraphicsTextItem* label = nullptr;
    QGraphicsTextItem* labelShadow = nullptr;
};

// ---------------- Pantalla: LevelArte ----------------
class LevelArteScreen : public Screen {
    Q_OBJECT
public:
    explicit LevelArteScreen(QObject* parent=nullptr);
    ~LevelArteScreen() override;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private slots:
    void tick();

private:
    // Escena y fondo
    GameScene*  m_scene = nullptr;
    Background* m_bg    = nullptr;

    // Timers
    QTimer m_timer;

    // Player
    Spaceship* m_ship = nullptr;
    QSet<int>  m_keys;

    // Preguntas (ahora con cola)
    struct Question { QString text; QStringList options; int correct; };
    QQueue<Question> m_qQueue;
    Question         m_currentQ;
    bool             m_hasCurrent = false;

    // Progreso / score
    int m_score  = 0;
    int m_questionNumber = 0;
    int m_correctThisRun = 0;
    int m_totalThisRun   = 0;
    bool m_awardedLife   = false;

    // Recursos
    QPixmap m_pxMeteor;
    QGraphicsTextItem* m_qText = nullptr;
    int  m_waveId = 0;
    int  m_pendingSpawns = 0;
    QPixmap m_pxExplosion;

    // Helpers
    void setupQuestions();
    void spawnQuestionWave();
    void addMeteorOption(const QRectF& R, const Question& q, int optIdx);
    void checkBulletCollisions();
    void checkShipCollisions();

    // Instrucciones
    bool m_showingInstructions = false;
    QGraphicsRectItem* m_instrBG  = nullptr;
    QGraphicsTextItem* m_instrTxt = nullptr;
    void showInstructions();
    void hideInstructions();
    void startAfterInstructions();
    bool m_gameActive = false;

    // Feedback por pregunta
    QGraphicsTextItem* m_feedbackTxt = nullptr;

    // Resultado de partida
    bool m_gameOver = false;
    bool m_won = false;
    QGraphicsRectItem* m_resultBG = nullptr;
    QGraphicsTextItem* m_resultTxt = nullptr;

    void showFeedback(bool correct);
    void endGame(bool won);
signals:
    void quizFinished(int correctCount);
};

// ---------------- Explosión simple ----------------
class Explosion : public QGraphicsPixmapItem {
public:
    explicit Explosion(const QPixmap& px, const QPointF& center) {
        setPixmap(px);
        setOffset(-px.width()/2.0, -px.height()/2.0);
        setPos(center);
        setZValue(95);
    }
};
