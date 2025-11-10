#pragma once
#include "screen.h"
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QMediaPlayer>
#include <QGraphicsProxyWidget>
#include <QVideoWidget>
#include <QUrl>
#include <QObject>
#include <QMetaObject>
#include <QMediaPlayer>
#include <QGraphicsVideoItem>
#include <QAudioOutput>


class GameScene;
class GameView;
class Background;
class Robot;
class Spaceship;
class QMediaPlayer;
class QGraphicsVideoItem;
class QAudioOutput;

class Level1Screen : public Screen {
    Q_OBJECT
public:
    explicit Level1Screen(QObject* parent=nullptr);
    ~Level1Screen() override;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;

    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;
    void onResize(const QSize& viewSize) override;

private slots:
    void handleContinuousInput();

private:

    double m_bandTopY = std::numeric_limits<double>::quiet_NaN();
    double m_bandBottomY = std::numeric_limits<double>::quiet_NaN();
    QPointer<GameScene>  m_scene;
    Background*          m_bgItem = nullptr;
    QPointer<Robot>      m_robot;
    QPointer<Spaceship>  m_ship;

    QSet<int> m_keys;
    QTimer    m_inputTimer;
    bool      m_wasMoving    = false;
    bool      m_enteringShip = false;

    static void placeOnGround(QGraphicsPixmapItem* item, const QGraphicsScene* scene,
                              double xScene, double marginBottom = 2.0);
    static double leftXFor (QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginLeft);
    static double rightXFor(QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginRight);

    void createWorld();
    void initialPlaceItems();
    QGraphicsVideoItem* m_videoItem = nullptr;
    QMediaPlayer* m_videoPlayer = nullptr;
    QVideoWidget* m_videoWidget = nullptr;
    QAudioOutput* m_audioOutput = nullptr;

    QGraphicsProxyWidget* m_videoProxy = nullptr;
    bool m_introPlayed = false;

    void playIntroVideo();

};
