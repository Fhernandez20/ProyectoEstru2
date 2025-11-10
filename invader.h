#pragma once
#include <QGraphicsPixmapItem>
#include <QTimer>
#include <QVector>
#include <QObject>

class ExternalTicker;

class Invader : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    enum class State { Run, Attack };

    explicit Invader(QObject* parent=nullptr);

    void addRunFromStrip(const QString& qrcPath, int frames);
    void addAttackFromStrip(const QString& qrcPath, int frames);

    void setFPS(int fps);
    void setState(State s, bool force=false);

    void setTargetX(qreal x) { m_targetX = x; }
    void setBaseSpeed(qreal s) { m_baseSpeed = s; }
    void setBoost(qreal factor, int ms);

    void attachToExternalTicker(QObject* ticker);
    void detachExternalTicker();

signals:
    void reachedTarget();
    void attackFinished();

private slots:
    void onTick();
    void endBoost();

private:
    struct Anim {
        QVector<QPixmap> frames;
        bool loop = true;
    };
    QMap<State, Anim> m_anims;
    State m_state = State::Run;

    int   m_index = 0;
    int   m_fps   = 8;
    qreal m_targetX = 0.0;

    qreal m_baseSpeed = 1.6;
    qreal m_boostMul  = 1.0;
    QTimer m_boostTimer;

    QObject* m_externalTicker = nullptr;

    void applyFrame();
    qreal currentSpeed() const { return m_baseSpeed * m_boostMul; }
};
