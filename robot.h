#pragma once
#include <QObject>
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QTimer>
#include <QString>
#include <unordered_map>
#include <vector>
#include <limits>
#include <QElapsedTimer>

class Robot : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    enum class State  { Idle, Run, Attack, Hurt, Death, Wake };
    enum class Facing { Left, Right };

    explicit Robot(QGraphicsItem* parent=nullptr);

    void setTargetVisualPx(double px);

    void setFPS(int fps);

    void setFacing(Facing f);
    void setState(State s, bool force=false);

    void initDefaultAnimations(int wakeFrames = 6,
                               int idleFrameIndex = 3,
                               int runFrames  = 6);

    void moveStep(double dx, double dy);

    void addAnimation(State s, const QString& qrcPath, int totalFramesInSheet, bool loop);
    void addAnimation(State s, const QString& qrcPath, int totalFramesInSheet,
                      int startFrame, int count, bool loop);

    void addDeathAnimation(const QString& qrcPath, int totalFramesInSheet);
    void playDeath(bool hideWhenDone = false);

    void attachToExternalTicker(QTimer* external);
    void detachExternalTicker();

    void setWakeAfterMs(int ms) { m_wakeAfterMs = qMax(500, ms); restartWakeTimer(); }
    enum class Skin { DefaultGreen, White };

    void setSkin(Skin s);

    void playAttack() { setState(State::Attack,true); noteUserActivity(); }
    void playHurt()   { setState(State::Hurt,true); noteUserActivity(); }

public slots:
    void noteUserActivity() { restartWakeTimer(); }

signals:
    // === NUEVO ===
    void deathFinished();

private slots:
    void onTick();

private:
    struct Anim {
        QPixmap sheet;
        std::vector<QPixmap> frames;
        bool loop = true;
    };

    QTimer m_timer;
    std::unordered_map<State, Anim> m_anims;

    State   m_state    = State::Idle;
    Facing  m_face     = Facing::Right;
    int     m_animFps  = 8;
    int     m_frameMs  = 125;
    int     m_index    = 0;
    double  m_targetPx = 96.0;
    double  m_groundY  = std::numeric_limits<double>::quiet_NaN();

    QElapsedTimer m_clock;
    qint64 m_lastAdvanceMs = 0;

    void rebuildFrames(Anim& a, int frames);
    void rebuildFramesRange(Anim& a, int totalFramesInSheet, int start, int count);
    void applyFrame();
    double scaleFor(const QPixmap& px) const;

    QTimer     m_wakeTimer;
    int        m_wakeAfterMs = 5000;
    void restartWakeTimer() {
        m_wakeTimer.stop();
        m_wakeTimer.start(m_wakeAfterMs);
    }

    bool m_hideOnDeath = false;

    Skin m_skin = Skin::DefaultGreen;

    void reloadSkinAnimations();

    int kRunFrames()    const { return 6; }
    int kAttackFrames() const { return 10; }
    int kDDFrames()     const { return 8; }
    int kHurtCount()    const { return 3; }
};
