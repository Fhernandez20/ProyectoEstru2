#include "spaceship.h"
#include <QtMath>
#include <algorithm>

Spaceship::Spaceship(QGraphicsItem* parent)
    : QGraphicsPixmapItem(parent)
{
    setTransformationMode(Qt::FastTransformation);
    setZValue(-1);

    connect(&m_timer, &QTimer::timeout, this, &Spaceship::onTick);
    m_timer.setInterval(16); // ~60Hz driver
    m_timer.start();

    m_clock.start();
}

void Spaceship::loadFrames(const std::vector<QString>& qrcPaths)
{
    m_frames.clear();
    for (const auto& p : qrcPaths) {
        QPixmap px(p);
        if (!px.isNull()) m_frames.push_back(std::move(px));
    }
    m_index = 0;
    m_lastAdvanceMs = m_clock.elapsed();
    applyFrame();
}

void Spaceship::startIdle(int fps) {
    fps = std::max(1, fps);
    m_frameMs = 1000 / fps;   // velocidad de animación desacoplada
    // el m_timer ya corre a ~60Hz; no tocamos su intervalo
}

void Spaceship::setTargetHeightPx(double px) { m_targetH = px; applyFrame(); }
void Spaceship::setInteractRadius(double r)  { m_radius = r; }

bool Spaceship::canInteractWith(QGraphicsItem* other) const
{
    if (!other) return false;
    return QLineF(scenePos(), other->scenePos()).length() <= m_radius;
}

void Spaceship::onTick()
{
    if (m_frames.empty()) return;

    const qint64 now = m_clock.elapsed();
    if (now - m_lastAdvanceMs < m_frameMs) {
        return; // aún no toca cambiar frame
    }
    m_lastAdvanceMs = now;

    m_index = (m_index + 1) % int(m_frames.size());
    applyFrame();
}

void Spaceship::applyFrame()
{
    if (m_frames.empty()) return;
    const QPixmap& f = m_frames[ std::min(m_index, int(m_frames.size()) - 1) ];
    setPixmap(f);
    setOffset(-f.width()/2, -f.height()/2);

    const double s = m_targetH / double(f.height());
    setScale(s);
}

void Spaceship::attachToExternalTicker(QTimer* external) {
    disconnect(&m_timer, &QTimer::timeout, this, &Spaceship::onTick);
    m_timer.stop();
    if (external) {
        connect(external, &QTimer::timeout, this, &Spaceship::onTick, Qt::UniqueConnection);
    }
}

void Spaceship::detachExternalTicker() {
    disconnect(nullptr, nullptr, this, nullptr);
    connect(&m_timer, &QTimer::timeout, this, &Spaceship::onTick);
    m_timer.setInterval(16);
    if (!m_timer.isActive()) m_timer.start();
}
