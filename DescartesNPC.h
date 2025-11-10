#pragma once
#include <QGraphicsPixmapItem>
#include <QTimer>
#include <QObject>

class DescartesNPC : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    explicit DescartesNPC(const QPixmap& sheet,
                          int frameCount,
                          QGraphicsItem* parentItem = nullptr)
        : QObject(), QGraphicsPixmapItem(parentItem),
        m_sheet(sheet),
        m_frameCount(frameCount)
    {
        if (m_sheet.isNull() || frameCount <= 0) return;

        m_frameWidth  = m_sheet.width() / frameCount;
        m_frameHeight = m_sheet.height();

        setPixmap(frameAt(0));

        // Centro del sprite
        setOffset(-m_frameWidth/2, -m_frameHeight/2);

        // Timer de animación
        connect(&m_timer, &QTimer::timeout, this, &DescartesNPC::onTick);
        m_timer.start(140); // 7 FPS (ajustable)
    }

    void setBasePos(const QPointF& p) {
        m_basePos = p;
        QGraphicsPixmapItem::setPos(p);
    }

private slots:
    void onTick() {
        if (m_frameCount > 1) {
            m_currentFrame = (m_currentFrame + 1) % m_frameCount;
            setPixmap(frameAt(m_currentFrame));
        }

        // Bobbing suave
        m_time += 0.05;
        const qreal dy = 3.0 * std::sin(m_time);
        QGraphicsPixmapItem::setPos(m_basePos + QPointF(0, dy));
    }

private:
    QPixmap frameAt(int index) const {
        return m_sheet.copy(index * m_frameWidth, 0, m_frameWidth, m_frameHeight);
    }

    QTimer m_timer;
    QPixmap m_sheet;

    int m_frameCount;
    int m_frameWidth  = 0;
    int m_frameHeight = 0;
    int m_currentFrame = 0;

    QPointF m_basePos;
    qreal m_time = 0.0;
};
