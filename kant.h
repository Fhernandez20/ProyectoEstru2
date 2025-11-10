#pragma once
#include <QObject>
#include <QGraphicsPixmapItem>
#include <QTimer>

class Kant : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    explicit Kant(const QString& spriteSheet,
                  int frameW,
                  int frameH,
                  int frameCount = 3,
                  int fps = 4,
                  QGraphicsItem* parent = nullptr)
        : QObject(), QGraphicsPixmapItem(parent),
        m_sheet(spriteSheet), m_frameW(frameW), m_frameH(frameH),
        m_frameCount(frameCount)
    {
        m_pix = QPixmap(m_sheet);
        if (!m_pix.isNull()) {
            setOffset(-m_frameW/2.0, -m_frameH/2.0);
            setFrame(0);
            connect(&m_timer, &QTimer::timeout, this, &Kant::advanceFrame);
            setFPS(fps);
            m_timer.start();
        }
        setZValue(6);
    }

    void setFPS(int fps) {
        m_timer.setInterval(qMax(1, 1000 / qMax(1, fps)));
    }

    void setFrame(int i) {
        m_frame = (i % qMax(1, m_frameCount));
        if (!m_pix.isNull()) {
            const int x = m_frame * m_frameW;
            setPixmap(m_pix.copy(x, 0, m_frameW, m_frameH));
        }
    }

public slots:
    void advanceFrame() { setFrame(m_frame + 1); }

private:
    QString  m_sheet;
    QPixmap  m_pix;
    int      m_frameW = 32;
    int      m_frameH = 32;
    int      m_frameCount = 3;
    int      m_frame = 0;
    QTimer   m_timer;
};
