#pragma once
#include <QObject>
#include <QGraphicsPixmapItem>
#include <QTimer>
#include <vector>
#include <QElapsedTimer>

class Spaceship : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    explicit Spaceship(QGraphicsItem* parent=nullptr);

    void loadFrames(const std::vector<QString>& qrcPaths);

    void startIdle(int fps = 8);

    void setTargetHeightPx(double px);
    void setInteractRadius(double r);
    bool canInteractWith(QGraphicsItem* other) const;

    void attachToExternalTicker(QTimer* external);
    void detachExternalTicker();

signals:
    void activated();

private slots:
    void onTick();

private:
    std::vector<QPixmap> m_frames;
    QTimer  m_timer;
    QElapsedTimer m_clock;
    qint64  m_lastAdvanceMs = 0;
    int     m_frameMs = 125;
    int     m_index   = 0;
    double  m_targetH = 48.0;
    double  m_radius  = 64.0;

    void applyFrame();
};
