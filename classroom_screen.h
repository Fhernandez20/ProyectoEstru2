#pragma once
#include "screen.h"

#include <QPointer>
#include <QTimer>
#include <QSet>
#include <QQueue>
#include <QGraphicsEllipseItem>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <limits>

class GameScene;
class GameView;
class Background;
class Robot;
class DescartesNPC;
class Kant;


class ClassroomScreen : public Screen {
    Q_OBJECT
public:
    explicit ClassroomScreen(QObject* parent=nullptr);
    ~ClassroomScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

protected:
    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;

private slots:
    void handleContinuousInput();

private:
    // ===== Mundo base =====
    int m_correctThisMini = 0;
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;
    QPointer<Robot>     m_player;

    // Input
    QSet<int> m_keys;
    QTimer    m_inputTimer;
    bool      m_wasMoving = false;

    // Banda vertical (límites de Y)
    double m_bandTopY    = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();

    void buildWorld();
    void layoutWorld();
    // --- Intro de Kant al entrar ---
    bool m_introShown  = false;
    bool m_introActive = false;
    void showKantIntro();


    QPointer<DescartesNPC> m_descartes = nullptr;

    // ===== Interacción / Hotspots =====
    enum class SpotType { BookEthics, BookKnowledge, SolarSystem, Board, Plants, KantNPC };

    struct Hotspot {
        SpotType type;
        QPointF  pos;
        double   radius = 40.0;
        QString hint;
        bool    seen = false;
        QGraphicsPixmapItem* sprite = nullptr;
    };

    bool panelVisible() const {
        return (m_dialogPanel && m_dialogPanel->isVisible());
    }


    // === Progreso de pistas ===
    bool allCluesSeen() const;
    int  countSeen() const;

    // === Fases del quiz ===
    enum class QuizPhase { Hidden, ShowingQuestion, WaitingAnswer, ShowingFeedback };
    QuizPhase m_quizPhase = QuizPhase::Hidden;

    QList<Hotspot> m_spots;
    QGraphicsTextItem* m_pressEHint = nullptr;

    void buildHotspots();
    void buildKant();
    void ensurePressEHint();
    void updatePressEHint(const QPointF& playerPos);
    int  spotNear(const QPointF& p) const; // idx o -1
    void interactWith(int idx);

    struct Question {
        QString stem;
        QStringList options;
        int correctIndex = 0;
    };

    QQueue<Question> m_kantQueue;
    bool m_quizActive = false;

    QGraphicsRectItem*       m_dialogPanel = nullptr;
    QGraphicsTextItem*       m_dialogText  = nullptr;
    QGraphicsSimpleTextItem* m_dialogFooter = nullptr;

    void startKantQuiz();
    void showNextQuestion();
    void submitAnswer(int optionIndex);
    void showPanel(const QString& text, const QString& footer = QString());
    void hidePanel();

    // Helpers de pistas
    void showHint(const QString& text);
    void hideHint();

    QPointer<Kant> m_kant = nullptr; 

    bool m_waitingNextQuestion = false;

    bool allPistasVistas() const;

    QPointF m_exitSpot;
    double  m_exitRadius = 90.0;
    bool    m_nearExit = false;
    bool    m_quizDone = false;

    void updateExitHint();
signals:
    void quizFinished(int correctInMini);
};
