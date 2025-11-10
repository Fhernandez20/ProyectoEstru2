#include "team_select_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "game_theme.h"

#include <QTimer>
#include <QGraphicsPixmapItem>
#include <QtMath>

TeamSelectScreen::TeamSelectScreen(QObject* parent) : Screen(parent) {}

void TeamSelectScreen::onEnter(GameView* view) {
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);
    if (view) view->setScene(m_scene);

    // Fondo (mismo patrón que L3 para mantener estética)
    m_bg = new Background(QPixmap(":/BackGround.png"));
    m_scene->addItem(m_bg);
    m_bg->fitToRect(m_scene->sceneRect());

    // Robots: izquierda (empirista/verde), derecha (racionalista/blanco)
    m_left  = new Robot();  m_scene->addItem(m_left);
    m_right = new Robot();  m_scene->addItem(m_right);

    // Animaciones por defecto (usa tus sheets integradas en Robot)
    // Empirista (verde)
    m_left->initDefaultAnimations(6,3,6);
    // si tus rutas verdes son las actuales, no hagas más

    // Racionalista (blanco)
    m_right->initDefaultAnimations(6,3,6);
    // reemplaza las hojas por las blancas:
    m_right->addAnimation(Robot::State::Wake, ":/robot_wake_white.png", 6, false);
    m_right->addAnimation(Robot::State::Idle, ":/robot_wake_white.png", 6, 3, 1, true);
    m_right->addAnimation(Robot::State::Run,  ":/robot_run_white.png", 6, true);


    m_left->setState(Robot::State::Idle, true);
    m_right->setState(Robot::State::Idle, true);

    m_left->setFacing(Robot::Facing::Right); // mirando hacia el centro
    m_right->setFacing(Robot::Facing::Left);

    // Un pequeño scale homogéneo para que se vean del mismo tamaño
    m_left->setScale(1.0);
    m_right->setScale(1.0);

    // UI (título, hint, labels y marcos)
    buildUI();

    // Primera selección: izquierda (empirista)
    m_selectRight = false;
    updateSelectionBox();

    // Forzar primer layout
    if (view && view->viewport())
        onResize(view->viewport()->size());
    else
        onResize(QSize(int(m_scene->sceneRect().width()),
                       int(m_scene->sceneRect().height())));
}

void TeamSelectScreen::onExit() {
    if (m_scene) {
        m_scene->clear();
        m_scene->deleteLater();
        m_scene = nullptr;
    }
    m_bg = nullptr;
    m_left = nullptr;
    m_right= nullptr;

    m_title = m_hint = m_leftLbl = m_rightLbl = nullptr;
    m_leftBox = m_rightBox = nullptr;
}

void TeamSelectScreen::onResize(const QSize& s) {
    if (!m_scene) return;
    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());

    const QRectF r = m_scene->sceneRect();

    // Posicionar robots simétricos
    const qreal kLift = 90.0;       // elevar un poco del “suelo visual”
    const qreal kMargin = 120.0;    // margen lateral
    const qreal groundY = r.bottom() - 8.0;

    if (m_left) {
        const qreal w = m_left->pixmap().width()  * std::abs(m_left->scale());
        const qreal h = m_left->pixmap().height() * std::abs(m_left->scale());
        const qreal x = r.left() + kMargin + w/2.0;
        const qreal y = groundY - h/2.0;
        m_left->setPos(x, y - kLift);
    }

    if (m_right) {
        const qreal w = m_right->pixmap().width()  * std::abs(m_right->scale());
        const qreal h = m_right->pixmap().height() * std::abs(m_right->scale());
        const qreal x = r.right() - kMargin - w/2.0;
        const qreal y = groundY - h/2.0;
        m_right->setPos(x, y - kLift);
    }

    layoutAll();
}

void TeamSelectScreen::buildUI() {
    using UiTheme::fontLarge;
    using UiTheme::fontMedium;
    using UiTheme::text;
    using UiTheme::applyGlow;

    if (!m_title) {
        m_title = m_scene->addText("ELIGE TU BANDO", fontLarge(true));
        m_title->setDefaultTextColor(text());
        m_title->setZValue(900);
        applyGlow(m_title);
    }
    if (!m_hint) {
        m_hint = m_scene->addText("A/D o ←/→ para elegir • ENTER confirmar • ESC volver", fontMedium());
        m_hint->setDefaultTextColor(text());
        m_hint->setZValue(900);
        applyGlow(m_hint);
    }
    if (!m_leftLbl) {
        m_leftLbl = m_scene->addText("Empirista", fontMedium(true));
        m_leftLbl->setDefaultTextColor(UiTheme::accent());
        m_leftLbl->setZValue(900);
        applyGlow(m_leftLbl);
    }
    if (!m_rightLbl) {
        m_rightLbl = m_scene->addText("Racionalista", fontMedium(true));
        m_rightLbl->setDefaultTextColor(UiTheme::accent());
        m_rightLbl->setZValue(900);
        applyGlow(m_rightLbl);
    }
    if (!m_leftBox) {
        m_leftBox = m_scene->addRect(QRectF(), QPen(QColor("#66CCFF"), 3), Qt::NoBrush);
        m_leftBox->setZValue(850);
    }
    if (!m_rightBox) {
        m_rightBox = m_scene->addRect(QRectF(), QPen(QColor("#606b8a"), 3), Qt::NoBrush);
        m_rightBox->setZValue(850);
    }
}

void TeamSelectScreen::layoutAll() {
    if (!m_scene) return;
    const QRectF r = m_scene->sceneRect();

    // Marco proporcional alrededor de cada robot
    const QSizeF box(220, 170);
    if (m_leftBox && m_left) {
        QPointF c = m_left->pos();
        m_leftBox->setRect(QRectF(QPointF(-box.width()/2, -box.height()/2), box));
        m_leftBox->setPos(c.x(), c.y()-10);
    }
    if (m_rightBox && m_right) {
        QPointF c = m_right->pos();
        m_rightBox->setRect(QRectF(QPointF(-box.width()/2, -box.height()/2), box));
        m_rightBox->setPos(c.x(), c.y()-10);
    }

    // Labels encima
    if (m_leftLbl && m_left)  m_leftLbl->setPos(m_left->pos().x()-50,  r.bottom()-220);
    if (m_rightLbl && m_right) m_rightLbl->setPos(m_right->pos().x()-65, r.bottom()-220);

    // Título + hint centrados
    if (m_title) {
        m_title->setPos(r.center().x() - m_title->boundingRect().width()/2.0,
                        r.top() + 50);
    }
    if (m_hint) {
        m_hint->setPos(r.center().x() - m_hint->boundingRect().width()/2.0,
                       r.top() + 95);
    }
}

void TeamSelectScreen::updateSelectionBox() {
    if (!m_leftBox || !m_rightBox) return;
    m_leftBox ->setPen(QPen(QColor(m_selectRight ? "#606b8a" : "#66CCFF"), 3));
    m_rightBox->setPen(QPen(QColor(m_selectRight ? "#66CCFF" : "#606b8a"), 3));
}

void TeamSelectScreen::onKeyPress(int key) {
    if (key == Qt::Key_Left  || key == Qt::Key_A) { m_selectRight = false; updateSelectionBox(); }
    if (key == Qt::Key_Right || key == Qt::Key_D) { m_selectRight = true;  updateSelectionBox(); }
    if (key == Qt::Key_1) { m_selectRight = false; updateSelectionBox(); }
    if (key == Qt::Key_2) { m_selectRight = true;  updateSelectionBox(); }

    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
        // true  -> racionalista/blanco   ; false -> empirista/verde
        emit teamChosen(m_selectRight);
    }
    if (key == Qt::Key_Escape) {
        emit requestScreenChange("LevelMap");
    }
}
