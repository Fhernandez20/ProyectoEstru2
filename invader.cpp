#include "invader.h"
#include <QPixmap>
#include <QGraphicsScene>
#include <QTimer>
#include <QtMath>
#include <QVariant>

static constexpr int kRunFrames = 6;
static constexpr int kAtkFrames = 6;

Invader::Invader(QObject* parent)
    : QObject(parent)
{
    setZValue(60);
    connect(&m_boostTimer, &QTimer::timeout, this, &Invader::endBoost);
    m_boostTimer.setSingleShot(true);
}

void Invader::addRunFromStrip(const QString& qrcPath, int frames)
{
    QPixmap sheet(qrcPath);
    Anim a; a.loop = true;
    if (!sheet.isNull() && frames > 0) {
        const int w = sheet.width();
        const int h = sheet.height() / frames;
        for (int i=0; i<frames; ++i) a.frames.push_back(sheet.copy(0, i*h, w, h));
    }
    m_anims[State::Run] = std::move(a);
    if (m_state == State::Run) applyFrame();
}

// Invader.cpp
void Invader::addAttackFromStrip(const QString& qrcPath, int frames)
{
    QPixmap sheet(qrcPath);
    Anim a;
    a.loop = false;
    if (!sheet.isNull() && frames > 0) {
        const int w = sheet.width();
        const int h = sheet.height() / frames;
        for (int i=0; i<frames; ++i)
            a.frames.push_back(sheet.copy(0, i*h, w, h));
    }
    m_anims[State::Attack] = std::move(a);
}



void Invader::setFPS(int fps) { m_fps = qMax(1, fps); }

void Invader::setState(State s, bool force)
{
    if (!force && s == m_state) return;
    m_state = s;
    m_index = 0;
    applyFrame();
}

void Invader::applyFrame()
{
    auto it = m_anims.find(m_state);
    if (it == m_anims.end() || it->frames.isEmpty()) return;
    setPixmap(it->frames[m_index % it->frames.size()]);
    setOffset(-pixmap().width()/2.0, -pixmap().height());
}

void Invader::attachToExternalTicker(QObject* ticker)
{
    if (m_externalTicker) detachExternalTicker();
    m_externalTicker = ticker;
    if (!m_externalTicker) return;
    connect(m_externalTicker, SIGNAL(timeout()), this, SLOT(onTick()));
}

void Invader::detachExternalTicker()
{
    if (!m_externalTicker) return;
    disconnect(m_externalTicker, nullptr, this, nullptr);
    m_externalTicker = nullptr;
}

void Invader::setBoost(qreal factor, int ms)
{
    m_boostMul = qMax<qreal>(0.2, factor);
    if (ms > 0) {
        m_boostTimer.start(ms);
    }
}

void Invader::endBoost()
{
    m_boostMul = 1.0;
}

void Invader::onTick()
{
    auto it = m_anims.find(m_state);
    if (it != m_anims.end() && !it->frames.isEmpty()) {
        static int tickCount = 0;
        tickCount = (tickCount + 1) % 1000;
        const int step = qMax(1, 60 / m_fps);
        if (tickCount % step == 0) {
            if (m_state == State::Attack && !it->loop) {
                if (m_index + 1 >= it->frames.size()) {
                    m_index = it->frames.size() - 1;
                    applyFrame();
                    emit attackFinished();
                } else {
                    ++m_index;
                    applyFrame();
                }
            } else {
                m_index = (m_index + 1) % it->frames.size();
                applyFrame();
            }
        }
    }

    if (m_state == State::Attack) return;

    const qreal x0 = x();
    const qreal dx = currentSpeed() * ((m_targetX > x0) ? +1.0 : -1.0);
    const qreal x1 = x0 + dx;

    if ((dx > 0 && x1 >= m_targetX) || (dx < 0 && x1 <= m_targetX)) {
        setX(m_targetX);
        emit reachedTarget();
    } else {
        setX(x1);
    }
}
