#include "robot.h"
#include <algorithm>
#include <cmath>

Robot::Robot(QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent)
{
    setTransformationMode(Qt::FastTransformation);  // pixel-art nítido
    setZValue(0);

    // El timer interno solo “dispara” ticks; la velocidad real la gobierna m_frameMs
    connect(&m_timer, &QTimer::timeout, this, &Robot::onTick);
    m_timer.setInterval(16); // ~60Hz
    m_timer.start();

    m_clock.start(); // reloj para controlar la cadencia de frames
    setFPS(8);       // anim ~8 FPS por defecto

    m_wakeTimer.setSingleShot(true);
    connect(&m_wakeTimer, &QTimer::timeout, this, [this]{
        if (m_state == State::Idle) {            // solo si estaba quieto
            setState(State::Wake, true);        // tu onTick lo regresará a Idle al terminar
        }
        // no reiniciamos aquí; se reinicia cuando haya actividad (noteUserActivity)
    });
    restartWakeTimer();
    setCacheMode(QGraphicsItem::DeviceCoordinateCache);
}

void Robot::setTargetVisualPx(double px) { m_targetPx = px; applyFrame(); }

void Robot::setFPS(int fps) {
    m_animFps = std::max(1, fps);
    m_frameMs = 1000 / m_animFps;
    // Nota: m_timer SIEMPRE corre a ~60Hz; no tocamos su intervalo aquí.
}

void Robot::setFacing(Facing f) {
    if (m_face == f) return;
    m_face = f;
    applyFrame();
}

void Robot::setState(State s, bool force) {
    if (!force && m_state == s) return;
    m_state = s;
    m_index = 0;
    m_lastAdvanceMs = m_clock.elapsed();
    applyFrame();
}

void Robot::moveStep(double dx, double dy) { moveBy(dx, dy); }

void Robot::initDefaultAnimations(int wakeFrames, int idleFrameIndex, int runFrames)
{
    addAnimation(State::Wake,  ":/robot_wake.png", wakeFrames, false);
    addAnimation(State::Idle,  ":/robot_wake.png", wakeFrames,
                 std::max(0, idleFrameIndex), 1, true);
    addAnimation(State::Run,   ":/robot_run.png", runFrames, true);
    setState(State::Wake, true);
}

void Robot::addAnimation(State s, const QString& qrcPath, int totalFramesInSheet, bool loop) {
    Anim a; a.sheet = QPixmap(qrcPath); a.loop = loop;
    rebuildFrames(a, totalFramesInSheet);
    m_anims[s] = std::move(a);
    if (s == State::Idle && m_state == State::Idle) applyFrame();
}

void Robot::addAnimation(State s, const QString& qrcPath, int total, int startFrame, int count, bool loop) {
    Anim a; a.sheet = QPixmap(qrcPath); a.loop = loop;
    rebuildFramesRange(a, total, startFrame, count);
    m_anims[s] = std::move(a);
    if (s == State::Idle && m_state == State::Idle) applyFrame();
}

void Robot::rebuildFrames(Anim& a, int frames) {
    a.frames.clear();
    if (a.sheet.isNull() || frames <= 0) return;
    const int w  = a.sheet.width();
    const int fh = a.sheet.height() / frames; // tira vertical
    for (int i=0; i<frames; ++i) {
        QPixmap f = a.sheet.copy(0, i*fh, w, fh);
        a.frames.push_back(std::move(f));
    }
}

void Robot::rebuildFramesRange(Anim& a, int totalFramesInSheet, int start, int count) {
    a.frames.clear();
    if (a.sheet.isNull() || totalFramesInSheet <= 0 || count <= 0) return;

    const int w  = a.sheet.width();
    const int fh = a.sheet.height() / totalFramesInSheet; // tira vertical
    const int begin = std::max(0, start);
    const int end   = std::min(begin + count, totalFramesInSheet);

    for (int i = begin; i < end; ++i) {
        QPixmap f = a.sheet.copy(0, i * fh, w, fh);
        a.frames.push_back(std::move(f));
    }
}

double Robot::scaleFor(const QPixmap& px) const {
    const double h = px.height();
    return (h > 0.0) ? (m_targetPx / h) : 1.0;
}

void Robot::applyFrame() {
    auto it = m_anims.find(m_state);
    if (it == m_anims.end() || it->second.frames.empty()) return;

    const QPixmap& f = it->second.frames[
        std::min<int>(m_index, int(it->second.frames.size()) - 1)
    ];

    setPixmap(f);
    setOffset(-f.width()/2, -f.height()/2);

    const double s = scaleFor(f);

    QTransform tr;
    const double sx = (m_face == Facing::Left) ? -s : s;
    const double sy = s;
    tr.scale(sx, sy);
    setTransform(tr);
    setTransformOriginPoint(0, 0);

    if (!std::isnan(m_groundY)) {
        const double h = f.height() * std::abs(s);
        const double yTopCentered = m_groundY - h/2.0;
        setY(yTopCentered);
    }
}

void Robot::onTick() {
    auto it = m_anims.find(m_state);
    if (it == m_anims.end() || it->second.frames.empty()) return;

    // Gate por tiempo real
    const qint64 now = m_clock.elapsed();
    if (now - m_lastAdvanceMs < m_frameMs) {
        return;
    }
    m_lastAdvanceMs = now;

    m_index++;
    // ... dentro de Robot::onTick(), después de avanzar m_index ...
    if (m_index >= int(it->second.frames.size())) {
        if (it->second.loop) {
            m_index = 0;
        } else {
            m_index = int(it->second.frames.size()) - 1; // último frame

            if (m_state == State::Death) {
                if (m_hideOnDeath) setVisible(false);
                emit deathFinished();
                // Importante: NO cambiar a Idle. Mantener el último frame.
            } else {
                // Para otros one-shot (Wake/Hurt), puedes volver a Idle si así lo hacías
                setState(State::Idle, true);
            }
        }
    }
    applyFrame();

}
void Robot::attachToExternalTicker(QTimer* external) {
    disconnect(&m_timer, &QTimer::timeout, this, &Robot::onTick);
    m_timer.stop();
    if (external) {
        connect(external, &QTimer::timeout, this, &Robot::onTick, Qt::UniqueConnection);
    }
}

void Robot::detachExternalTicker() {
    disconnect(nullptr, nullptr, this, nullptr);
    connect(&m_timer, &QTimer::timeout, this, &Robot::onTick);
    m_timer.setInterval(16);
    m_timer.start();
}
void Robot::addDeathAnimation(const QString& qrcPath, int totalFramesInSheet)
{
    Anim a;
    a.sheet = QPixmap(qrcPath);
    a.loop  = false; // one-shot

    if (a.sheet.isNull() || totalFramesInSheet <= 0) {
        qWarning("Robot::addDeathAnimation: NO cargo hoja '%s' o frames <= 0",
                 qPrintable(qrcPath));
        m_anims[State::Death] = std::move(a);
        return;
    }

    const int frameW = a.sheet.width();
    const int frameH = a.sheet.height() / totalFramesInSheet;

    a.frames.reserve(totalFramesInSheet);
    for (int i = 0; i < totalFramesInSheet; ++i) {
        a.frames.push_back(a.sheet.copy(0, i*frameH, frameW, frameH));
    }
    m_anims[State::Death] = std::move(a);
}

void Robot::playDeath(bool hideWhenDone)
{
    m_hideOnDeath = hideWhenDone;
    setState(State::Death, /*force=*/true); // arranca desde frame 0
}

// --- robot.cpp ---

void Robot::setSkin(Skin s)
{
    m_skin = s;                 // quita el early-return
    reloadSkinAnimations();     // SIEMPRE recarga las hojas
}

void Robot::reloadSkinAnimations()
{
    const bool white = (m_skin == Skin::White);

    const QString runPath = white ? QString(":/robot_run_white.png")
                                  : QString(":/robot_run.png");

    const QString atkPath = white ? QString(":/robot_attack_white.png")
                                  : QString(":/robot_attack.png");

    const QString ddPath  = white ? QString(":/damaged and death white.png")
                                 : QString(":/damaged and death.png");

    // RUN (loop completo)
    addAnimation(State::Run, runPath, kRunFrames(), /*loop=*/true);

    // 🔸 IDLE (loop) = 1er frame de RUN  (¡¡esto faltaba!!)
    addAnimation(State::Idle, runPath,
                 kRunFrames(), /*startFrame=*/0, /*count=*/1,
                 /*loop=*/true);

    // ATTACK (one–shot)
    addAnimation(State::Attack, atkPath, kAttackFrames(), /*loop=*/false);

    // HURT (one–shot): primeros kHurtCount() frames de damaged&death
    addAnimation(State::Hurt, ddPath, kDDFrames(),
                 /*startFrame=*/0, /*count=*/kHurtCount(),
                 /*loop=*/false);

    // DEATH (one–shot): toda la tira
    addDeathAnimation(ddPath, kDDFrames());

    setFPS(10);
    applyFrame();
}
