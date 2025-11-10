#include "hallway_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include <QtMath>
#include <algorithm>

HallwayScreen::HallwayScreen(QObject* parent) : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/hallway.png"));
    m_scene->addItem(m_bg);

    m_robot = new Robot();
    m_scene->addItem(m_robot);
    m_robot->setZValue(5);
    m_robot->setTargetVisualPx(96);
    m_robot->setFPS(6);
    m_robot->initDefaultAnimations(6,3,6);

    connect(&m_input, &QTimer::timeout, this, &HallwayScreen::tickInput);
    m_input.setInterval(16);
}

void HallwayScreen::onEnter(GameView* view)
{
    if (view) view->setScene(m_scene);

    if (m_robot) m_robot->attachToExternalTicker(m_scene->ticker());
    onResize(view ? view->viewport()->size() : QSize(1280,720));
    m_input.start();
}

void HallwayScreen::onExit()
{
    m_input.stop();
    if (m_robot) m_robot->detachExternalTicker();
}

void HallwayScreen::onResize(const QSize& sz)
{
    if (sz.width()<=0 || sz.height()<=0) return;

    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    layoutWorld();
}

void HallwayScreen::layoutWorld() {
    const QRectF r = m_scene->sceneRect();

    constexpr double kLeftMargin   = 70.0;
    constexpr double kGroundMargin = 2.0;
    constexpr double kRobotLift    = 82.0;

    if (m_robot && !m_robot->pixmap().isNull()) {
        const double w = m_robot->pixmap().width()  * std::abs(m_robot->scale());
        const double h = m_robot->pixmap().height() * std::abs(m_robot->scale());

        const double x = r.left() + kLeftMargin + w/2.0;
        const double ySuelo = r.bottom() - kGroundMargin - h/2.0;
        const double ySpawn = ySuelo - kRobotLift;

        m_robot->setPos(x, ySpawn);
        m_bandTopY    = ySuelo - 140.0;
        m_bandBottomY = ySuelo + 18.0;

        // --- Anclas de puertas ---
        const double classDoorX = r.center().x() + 150.0;
        const double labDoorX   = r.right() - 150.0;
        const double anchorY    = ySpawn;

        m_classDoorSpot = QPointF(classDoorX, anchorY);
        m_labDoorSpot   = QPointF(labDoorX,   anchorY);
    }

    updateDoorHint();
}

void HallwayScreen::onKeyPress(int key)
{
    m_keys.insert(key);

    if (m_robot) {
        bool movingKey = (key==Qt::Key_A || key==Qt::Key_D ||
                          key==Qt::Key_Left || key==Qt::Key_Right ||
                          key==Qt::Key_W || key==Qt::Key_S);
        if (movingKey && !m_wasMoving) {
            m_robot->setState(Robot::State::Run, true);
            m_wasMoving = true;
        }
        m_robot->noteUserActivity();
    }

    if (key == Qt::Key_Escape) {
        emit requestScreenChange("Level4");
        return;
    }
    if (key == Qt::Key_E) {
        if (m_isNearClassDoor) {
            if (m_scene) m_scene->hideHintText();
            emit requestScreenChange("ClassroomScreen");
            return;
        }
        if(m_isNearLabDoor){
            if(m_scene) m_scene->hideHintText();
            emit requestScreenChange("LaboratorioScreen");
            return;
        }
    }

}

void HallwayScreen::onKeyRelease(int key)
{
    m_keys.remove(key);

    if (m_robot) {
        const bool any = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left) ||
                         m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right) ||
                         m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_S);
        if (!any && m_wasMoving) {
            m_robot->setState(Robot::State::Idle, true);
            m_wasMoving = false;
        }
    }
}

void HallwayScreen::tickInput()
{
    if (!m_robot || !m_scene) return;

    const bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
    const bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);
    const bool up    = m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up);
    const bool down  = m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down);

    bool moving = false;
    const double speed = 2.6;
    const QRectF r = m_scene->sceneRect();
    const double marginX = 40.0;

    QPointF pos = m_robot->pos();
    QPointF target = pos;

    if (left)  { m_robot->setFacing(Robot::Facing::Left);
        target.setX(std::max(r.left() + marginX, pos.x() - speed)); moving = true; }

    if (right) { m_robot->setFacing(Robot::Facing::Right);
        target.setX(std::min(r.right() - marginX, pos.x() + speed)); moving = true; }

    if (up)    { target.setY(pos.y() - speed); moving = true; }
    if (down)  { target.setY(pos.y() + speed); moving = true; }

    updateDoorHint();

    if (!std::isnan(m_bandTopY) && !std::isnan(m_bandBottomY)) {
        target.setY(std::clamp(target.y(), m_bandTopY, m_bandBottomY));
    }

    if (target != m_robot->pos())
        m_robot->setPos(target);

    if (moving != m_wasMoving) {
        m_robot->setState(moving ? Robot::State::Run : Robot::State::Idle, true);
        m_wasMoving = moving;
    }
}

void HallwayScreen::updateDoorHint() {
    if (!m_scene || !m_robot) return;

    const QPointF rp = m_robot->pos();

    const double dClass = QLineF(rp, m_classDoorSpot).length();
    const double dLab   = QLineF(rp, m_labDoorSpot).length();

    m_isNearClassDoor = (dClass <= m_classDoorRadius);
    m_isNearLabDoor   = (dLab   <= m_labDoorRadius);

    if (m_isNearLabDoor) {
        m_scene->showHintText("Presiona E para entrar al laboratorio",
                              m_labDoorSpot + QPointF(0, -80));
    } else if (m_isNearClassDoor) {
        m_scene->showHintText("Presiona E para entrar al aula",
                              m_classDoorSpot + QPointF(0, -80));
    } else {
        m_scene->hideHintText();
    }
}
