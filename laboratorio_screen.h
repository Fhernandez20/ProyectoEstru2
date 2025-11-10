#pragma once
#include "screen.h"

#include <QPointer>
#include <QTimer>
#include <QSet>
#include <QQueue>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsPixmapItem>
#include <limits>

class GameScene;
class GameView;
class Background;
class Robot;
class DescartesNPC;

class LaboratorioScreen : public Screen {
    Q_OBJECT
public:
    explicit LaboratorioScreen(QObject* parent=nullptr);
    ~LaboratorioScreen() override = default;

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
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;
    QPointer<Robot>     m_player;
    int m_correctThisMini = 0;

    QSet<int> m_keys;
    QTimer    m_inputTimer;
    bool      m_wasMoving = false;

    double m_bandTopY = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();

    void buildWorld();
    void layoutWorld();

    enum class SpotType { MesaEvidencia, MesaAnalisis, MesaSintesis, MesaEnumeracion, DescartesNPC };

    struct Hotspot {
        SpotType type;
        QPointF  pos;
        double   radius = 40.0;
        QString  hint;
        QGraphicsPixmapItem* sprite = nullptr;
    };

    QList<Hotspot> m_spots;

    DescartesNPC* m_descartes = nullptr;

    QGraphicsRectItem*  m_dialogPanel  = nullptr;
    QGraphicsTextItem*  m_dialogText   = nullptr;
    QGraphicsTextItem*  m_dialogFooter = nullptr;

    void showPanel(const QString& text, const QString& footer=QString());
    void hidePanel();
    QRectF spotVisualRect(const Hotspot& s) const;

    QGraphicsTextItem* m_pressEHint = nullptr;
    void ensurePressEHint();
    void updatePressEHint(const QPointF& playerPos);

    int  spotNear(const QPointF& p) const;
    void interactWith(int idx);

    enum class Phase { Intro, Evidencia, Analisis, Sintesis, Enumeracion, DescartesFinal, Done };

    struct Question {
        QString stem;
        QStringList options;
        int correctIndex = 0;
    };

    Phase  m_phase = Phase::Intro;
    bool   m_quizActive = false;
    bool   m_waitingNext = false;
    bool   m_quizFinished = false;

    Question m_questions[5];

    bool m_seenEvidencia=false, m_seenAnalisis=false, m_seenSintesis=false, m_seenEnumeracion=false;

    void buildHotspots();
    void buildDescartes();

    void startCurrentPhaseQuestion();
    void showCurrentQuestion();
    void submitAnswer(int optionIndex);
    void gotoNextPhase();

    void tryExitToHallway();

signals:
    void quizFinished(int correctInMini);
};
