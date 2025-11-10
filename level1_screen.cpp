#include "level1_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "spaceship.h"
#include <QtMath>
#include <limits>
#include <qaudiooutput.h>

void Level1Screen::placeOnGround(QGraphicsPixmapItem* item, const QGraphicsScene* scene,
                                 double xScene, double marginBottom)
{
    const QRectF r = scene->sceneRect();
    const double h = item->pixmap().height() * std::abs(item->scale());
    const double y = r.bottom() - marginBottom - h/2.0;
    item->setPos(xScene, y);
}

double Level1Screen::leftXFor(QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginLeft)
{
    const QRectF r = scene->sceneRect();
    const double w = item->pixmap().width() * std::abs(item->scale());
    return r.left() + marginLeft + w/2.0;
}

double Level1Screen::rightXFor(QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginRight)
{
    const QRectF r = scene->sceneRect();
    const double w = item->pixmap().width() * std::abs(item->scale());
    return r.right() - marginRight - w/2.0;
}

Level1Screen::Level1Screen(QObject* parent)
    : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    createWorld();

    connect(&m_inputTimer, &QTimer::timeout, this, &Level1Screen::handleContinuousInput);
    m_inputTimer.setInterval(16);
}

Level1Screen::~Level1Screen() {}

void Level1Screen::onEnter(GameView* view)
{
    view->setScene(m_scene);

    if (m_robot) m_robot->attachToExternalTicker(m_scene->ticker());
    if (m_ship)  m_ship ->attachToExternalTicker(m_scene->ticker());

    onResize(view->viewport()->size());

    QMetaObject::invokeMethod(this, [this, view] {
        if (view && view->viewport())
            onResize(view->viewport()->size());

        playIntroVideo();

    }, Qt::QueuedConnection);

    m_inputTimer.start();
}



void Level1Screen::onExit()
{
    m_inputTimer.stop();
    if (m_robot) m_robot->detachExternalTicker();
    if (m_ship)  m_ship ->detachExternalTicker();
}


void Level1Screen::onResize(const QSize& viewSize)
{
    if (viewSize.width() <= 0 || viewSize.height() <= 0) return;

    m_scene->setSceneRect(0, 0, viewSize.width(), viewSize.height());
    if (m_bgItem) m_bgItem->fitToRect(m_scene->sceneRect());

    constexpr double kLeftMargin   = 80.0;
    constexpr double kGroundMargin = 2.0;
    constexpr double kRobotLift    = 80.0;
    constexpr double kBandUpPx     = 180;
    constexpr double kBandDownPx   = -25;

    const QRectF r = m_scene->sceneRect();

    if (m_robot) {
        const double w = m_robot->pixmap().width()  * std::abs(m_robot->scale());
        const double h = m_robot->pixmap().height() * std::abs(m_robot->scale());
        const double x = r.left()  + kLeftMargin + w/2.0;

        const double ySuelo = r.bottom() - kGroundMargin - h/2.0;

        const double ySpawn = ySuelo - kRobotLift;
        m_robot->setPos(x, ySpawn);

        m_bandTopY    = ySuelo - kBandUpPx;
        m_bandBottomY = ySuelo + kBandDownPx;
    }

    if (m_ship) {
        const double w = m_ship->pixmap().width()  * std::abs(m_ship->scale());
        const double h = m_ship->pixmap().height() * std::abs(m_ship->scale());
        const double x = r.right() - 100.0 - w/2.0;
        const double y = r.bottom() - kGroundMargin - h/2.0;
        m_ship->setPos(x, y);
    }
    if (m_videoWidget && m_videoProxy) {
        QSize size = viewSize;
        m_videoWidget->setFixedSize(size);
        m_videoProxy->setPos(0, 0);
    }


}

void Level1Screen::createWorld()
{
    m_bgItem = new Background(QPixmap(":/planet_background.png"));
    m_scene->addItem(m_bgItem);

    m_robot = new Robot();
    m_scene->addItem(m_robot);
    m_robot->setZValue(10);
    m_robot->setFacing(Robot::Facing::Right);
    m_robot->setTargetVisualPx(96);
    m_robot->setFPS(6);
    m_robot->initDefaultAnimations(6, 3, 6);

    m_ship = new Spaceship();
    m_scene->addItem(m_ship);
    m_ship->setZValue(5);
    m_ship->loadFrames({
        ":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
        ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"
    });
    m_ship->setTargetHeightPx(70);
    m_ship->setInteractRadius(100);
    m_ship->startIdle(6);


    initialPlaceItems();
}

void Level1Screen::initialPlaceItems() {
    if (!m_scene) return;

    const double xLeft  = leftXFor (m_robot, m_scene, 40.0);
    const double xRight = rightXFor(m_ship,  m_scene, 80.0);

    placeOnGround(m_robot, m_scene, xLeft);
    placeOnGround(m_ship,  m_scene, xRight);


}

// ---------- input ----------
void Level1Screen::onKeyPress(int key)
{
    m_keys.insert(key);
    if (m_robot) m_robot->noteUserActivity();
    if (key == Qt::Key_E && m_ship && m_robot) {
        if (m_ship->canInteractWith(m_robot)) {
            emit requestScreenChange("Map");
        }
    }
}

void Level1Screen::onKeyRelease(int key)
{
    m_keys.remove(key);

    if (m_robot) {
        QSet<int> movementKeys = {Qt::Key_A, Qt::Key_D, Qt::Key_Left, Qt::Key_Right,
                                  Qt::Key_W, Qt::Key_S, Qt::Key_Up, Qt::Key_Down};
        bool any = false;
        for (int k : movementKeys) { if (m_keys.contains(k)) { any = true; break; } }
        if (!any && m_wasMoving) {
            m_robot->setState(Robot::State::Idle, true);
            m_wasMoving = false;
        }
    }
}

void Level1Screen::handleContinuousInput()
{
    if (!m_robot || !m_scene || m_enteringShip) return;

    const bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
    const bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);
    const bool up    = m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up);
    const bool down  = m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down);

    bool isMoving = false;
    const double speed = 2.6;

    const QRectF sceneRect = m_scene->sceneRect();
    const double margin = 50.0;

    QPointF pos = m_robot->pos();
    QPointF target = pos;

    if (left)  { m_robot->setFacing(Robot::Facing::Left);
        target.setX(qMax(sceneRect.left() + margin, pos.x() - speed)); isMoving = true; }
    if (right) { m_robot->setFacing(Robot::Facing::Right);
        target.setX(qMin(sceneRect.right() - margin, pos.x() + speed)); isMoving = true; }
    if (up)    { target.setY(pos.y() - speed); isMoving = true; }
    if (down)  { target.setY(pos.y() + speed); isMoving = true; }

    if (!std::isnan(m_bandTopY) && !std::isnan(m_bandBottomY)) {
        target.setY(std::clamp(target.y(), m_bandTopY, m_bandBottomY));
    }

    if (m_ship) {
        if (!qFuzzyCompare(target.x(), pos.x())) {
            const qreal oldX = pos.x();
            m_robot->setX(target.x());
            if (m_robot->collidesWithItem(m_ship)) {
                m_robot->setX(oldX);
                target.setX(oldX);
            }
        }
        if (!qFuzzyCompare(target.y(), pos.y())) {
            const qreal oldY = pos.y();
            m_robot->setY(target.y());
            if (m_robot->collidesWithItem(m_ship)) {
                m_robot->setY(oldY);
                target.setY(oldY);
            }
        }
    }

    if (target != m_robot->pos())
        m_robot->setPos(target);

    if (isMoving != m_wasMoving) {
        m_robot->setState(isMoving ? Robot::State::Run : Robot::State::Idle, true);
        m_wasMoving = isMoving;
    }
}
void Level1Screen::playIntroVideo()
{
    if (m_introPlayed)
        return;

    m_introPlayed = true;

    m_videoItem = new QGraphicsVideoItem();
    m_videoItem->setSize(QSizeF(500, 475));
    m_scene->addItem(m_videoItem);

    // Centrar
    QSizeF sceneSize = m_scene->sceneRect().size();
    QSizeF videoSize = m_videoItem->boundingRect().size();
    qreal x = (sceneSize.width() - videoSize.width()) / 2.0;
    qreal y = (sceneSize.height() - videoSize.height()) / 2.0;
    y -= 20;
    m_videoItem->setPos(x, y);

    m_audioOutput = new QAudioOutput(this);
    m_videoPlayer = new QMediaPlayer(this);
    m_videoPlayer->setVideoOutput(m_videoItem);
    m_videoPlayer->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(50);

    m_videoPlayer->setSource(QUrl::fromLocalFile("C:/Users/fdhg0/ProyectoEstru2/narracionEspacial.mp4"));
    m_videoPlayer->play();

    connect(m_videoPlayer, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia) {
            m_scene->removeItem(m_videoItem);
            delete m_videoItem;
            m_videoItem = nullptr;
            m_videoPlayer->deleteLater();
            m_videoPlayer = nullptr;
        }
    });
}




