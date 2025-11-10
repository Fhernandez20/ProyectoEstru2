#include "level4_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "spaceship.h"
#include <QtMath>
#include <limits>
#include <algorithm>

static void placeOnGround(QGraphicsPixmapItem* item, const QGraphicsScene* scene,
                          double xScene, double marginBottom = 2.0)
{
    const QRectF r = scene->sceneRect();
    const double h = item->pixmap().height() * std::abs(item->scale());
    const double y = r.bottom() - marginBottom - h/2.0;
    item->setPos(xScene, y);
}

static double leftXFor(QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginLeft)
{
    const QRectF r = scene->sceneRect();
    const double w = item->pixmap().width() * std::abs(item->scale());
    return r.left() + marginLeft + w/2.0;
}

static double rightXFor(QGraphicsPixmapItem* item, const QGraphicsScene* scene, double marginRight)
{
    const QRectF r = scene->sceneRect();
    const double w = item->pixmap().width() * std::abs(item->scale());
    return r.right() - marginRight - w/2.0;
}

Level4Screen::Level4Screen(QObject* parent) : Screen(parent)
{
    m_scene = new GameScene(this);
    // tamaño provisional; se ajusta en onResize
    m_scene->setSceneRect(0,0,1280,720);

    buildWorld();

    // Input continuo (~60 FPS)
    connect(&m_inputTimer, &QTimer::timeout, this, &Level4Screen::handleContinuousInput);
    m_inputTimer.setInterval(16);
}

void Level4Screen::buildWorld()
{
    // Fondo de la base/júpiter
    m_bg = new Background(QPixmap(":/spacebase.png"));
    m_scene->addItem(m_bg);

    // Robot (misma lógica que usas en Level1)
    m_player = new Robot();
    m_scene->addItem(m_player);
    m_player->setZValue(10);
    m_player->setFacing(Robot::Facing::Right);
    m_player->setTargetVisualPx(96);
    m_player->setFPS(6);
    m_player->initDefaultAnimations(6, 3, 6);

    // Nave
    m_ship = new Spaceship();
    m_scene->addItem(m_ship);
    m_ship->setZValue(5);
    m_ship->loadFrames({
        ":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
        ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"
    });
    m_ship->setTargetHeightPx(70);
    m_ship->setInteractRadius(120);
    m_ship->startIdle(6);

    initialPlaceItems();
}

void Level4Screen::initialPlaceItems()
{
    if (!m_scene || !m_player || !m_ship) return;

    const double xLeft  = leftXFor (m_player, m_scene, 40.0);
    const double xRight = rightXFor(m_ship,   m_scene, 80.0);

    placeOnGround(m_player, m_scene, xLeft);
    placeOnGround(m_ship,   m_scene, xRight);
}

void Level4Screen::onEnter(GameView* view)
{
    if (view) view->setScene(m_scene);

    if (m_player) m_player->attachToExternalTicker(m_scene->ticker());
    if (m_ship)   m_ship  ->attachToExternalTicker(m_scene->ticker());

    if (view && view->viewport()) onResize(view->viewport()->size());
    QMetaObject::invokeMethod(this, [this, view]{
        if (view && view->viewport()) onResize(view->viewport()->size());
    }, Qt::QueuedConnection);

    m_inputTimer.start();
}

void Level4Screen::onExit()
{
    m_inputTimer.stop();
    if (m_scene) m_scene->hideHintText();
    if (m_player) m_player->detachExternalTicker();
    if (m_ship)   m_ship  ->detachExternalTicker();
}

void Level4Screen::onResize(const QSize& s)
{
    if (s.width()<=0 || s.height()<=0) return;

    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());

    // Ajustes estilo Level1
    constexpr double kLeftMargin   = 80.0;
    constexpr double kGroundMargin = 2.0;
    constexpr double kRobotLift    = 80.0;
    constexpr double kBandUpPx     = 140;
    constexpr double kBandDownPx   = -25;

    const QRectF r = m_scene->sceneRect();

    // Robot
    if (m_player) {
        const double w = m_player->pixmap().width()  * std::abs(m_player->scale());
        const double h = m_player->pixmap().height() * std::abs(m_player->scale());
        const double x = r.left() + kLeftMargin + w/2.0;

        const double yFloor = r.bottom() - kGroundMargin - h/2.0;
        const double ySpawn = yFloor - kRobotLift;
        m_player->setPos(x, ySpawn);

        m_bandTopY    = yFloor - kBandUpPx;
        m_bandBottomY = yFloor + kBandDownPx;
    }

    // Nave
    if (m_ship) {
        const double w = m_ship->pixmap().width()  * std::abs(m_ship->scale());
        const double h = m_ship->pixmap().height() * std::abs(m_ship->scale());
        const double x = r.right() - 100.0 - w/2.0;
        const double y = r.bottom() - kGroundMargin - h/2.0;
        m_ship->setPos(x, y);
    }

    // ----- Ancla de PUERTA -----
    constexpr double kDoorAnchorOffsetX = +100;
    const double doorX = r.center().x() + kDoorAnchorOffsetX;
    const double doorY = (m_player ? m_player->pos().y() : r.bottom() - 40.0);
    m_doorSpot = QPointF(doorX, doorY);

    updateDoorHint();
}

void Level4Screen::onKeyPress(int key)
{
    m_keys.insert(key);
    if (m_player) m_player->noteUserActivity();

    // Dentro de Level4Screen::onKeyPress(int key)
    if (key == Qt::Key_E) {
        // 1) Entrar a la base (puerta)
        if (m_isNearDoor) {
            m_hasEnteredBase = true;        // marca en esta instancia
            emit enteredBase();             // ✅ avisa a MainWindow (persistente)
            if (m_scene) m_scene->hideHintText();
            emit requestScreenChange("HallwayScreen");  // interior de la base
            return;
        }

        // 2) Subir a la nave solo si ya entró a la base
        if (m_ship && m_player && m_ship->canInteractWith(m_player)) {
            if (m_hasEnteredBase) {
                emit requestScreenChange("ResultScreen");
            } else {
                if (m_scene) {
                    m_scene->showHintText("Primero entra a la base.",
                                          m_player->pos() + QPointF(0, -80));
                }
            }
            return;
        }
    }


    if (key == Qt::Key_Escape) {
        emit requestScreenChange("LevelMap");
        return;
    }
}


void Level4Screen::onKeyRelease(int key)
{
    m_keys.remove(key);

    if (m_player) {
        QSet<int> movementKeys = {Qt::Key_A, Qt::Key_D, Qt::Key_Left, Qt::Key_Right,
                                  Qt::Key_W, Qt::Key_S, Qt::Key_Up,   Qt::Key_Down};
        bool any = false;
        for (int k : movementKeys) { if (m_keys.contains(k)) { any = true; break; } }
        if (!any && m_wasMoving) {
            m_player->setState(Robot::State::Idle, true);
            m_wasMoving = false;
        }
    }
}

void Level4Screen::handleContinuousInput()
{
    if (!m_player || !m_scene) return;

    const bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
    const bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);
    const bool up    = m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up);
    const bool down  = m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down);

    bool isMoving = false;
    const double speed = 2.6;

    const QRectF sceneRect = m_scene->sceneRect();
    const double margin = 50.0;

    QPointF pos = m_player->pos();
    QPointF target = pos;

    if (left)  { m_player->setFacing(Robot::Facing::Left);
        target.setX(std::max(sceneRect.left() + margin, pos.x() - speed)); isMoving = true; }
    if (right) { m_player->setFacing(Robot::Facing::Right);
        target.setX(std::min(sceneRect.right() - margin, pos.x() + speed)); isMoving = true; }
    if (up)    { target.setY(pos.y() - speed); isMoving = true; }
    if (down)  { target.setY(pos.y() + speed); isMoving = true; }

    // Banda vertical (limita cuánto puede subir/bajar)
    if (!std::isnan(m_bandTopY) && !std::isnan(m_bandBottomY)) {
        target.setY(std::clamp(target.y(), m_bandTopY, m_bandBottomY));
    }

    // Colisión eje-por-eje con la nave (igual que en Level1)
    if (m_ship) {
        if (!qFuzzyCompare(target.x(), pos.x())) {
            const qreal oldX = pos.x();
            m_player->setX(target.x());
            if (m_player->collidesWithItem(m_ship)) {
                m_player->setX(oldX);
                target.setX(oldX);
            }
        }
        if (!qFuzzyCompare(target.y(), pos.y())) {
            const qreal oldY = pos.y();
            m_player->setY(target.y());
            if (m_player->collidesWithItem(m_ship)) {
                m_player->setY(oldY);
                target.setY(oldY);
            }
        }
    }

    if (target != m_player->pos())
        m_player->setPos(target);

    if (isMoving != m_wasMoving) {
        m_player->setState(isMoving ? Robot::State::Run : Robot::State::Idle, true);
        m_wasMoving = isMoving;
    }

    updateDoorHint();
}

void Level4Screen::updateDoorHint()
{
    if (!m_scene || !m_player) return;

    const qreal dx = std::abs(m_player->pos().x() - m_doorSpot.x());
    const qreal dy = std::abs(m_player->pos().y() - m_doorSpot.y());
    m_isNearDoor = (std::hypot(dx, dy) <= m_doorRadius);

    if (m_isNearDoor) {
        m_scene->showHintText("Presiona E para entrar",
                              m_doorSpot + QPointF(0, -60));
    } else {
        // Solo ocultamos si no hay otros hints activos
        m_scene->hideHintText();
    }
}
