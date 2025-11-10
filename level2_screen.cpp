#include "level2_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "door.h"
#include "spaceship.h"
#include <cmath>
#include <QtMath>
#include <QPainter>
#include <algorithm>
#include <QRandomGenerator>
#include <QTextOption>
#include <QTextDocument>
#include "game_theme.h"

static bool s_playedArte     = false;
static bool s_playedPolitica = false;
static bool s_playedHistoria = false;
static bool s_playedCiencia  = false;
int Level2Screen::s_cycleLivesTotal = 0;

static void resetPlayedFlags() {
    s_playedArte = s_playedPolitica = s_playedHistoria = s_playedCiencia = false;
}



static double leftXFor (QGraphicsPixmapItem* it, const QGraphicsScene* s, double margin) {
    const QRectF r = s->sceneRect();
    const double w = it->pixmap().width() * std::abs(it->scale());
    return r.left() + margin + w/2.0;
}
static double rightXFor(QGraphicsPixmapItem* it, const QGraphicsScene* s, double margin) {
    const QRectF r = s->sceneRect();
    const double w = it->pixmap().width() * std::abs(it->scale());
    return r.right() - margin - w/2.0;
}
static void placeOnGround(QGraphicsPixmapItem* item, const QGraphicsScene* s,
                          double xScene, double groundMargin=2.0) {
    const QRectF r = s->sceneRect();
    const double h = item->pixmap().height() * std::abs(item->scale());
    const double y = r.bottom() - groundMargin - h/2.0;
    item->setPos(xScene, y);
}

// ---------------- ctor ----------------
Level2Screen::Level2Screen(QObject* parent) : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/spacestation.png"));
    m_scene->addItem(m_bg);

    m_robot = new Robot();
    m_scene->addItem(m_robot);
    m_robot->setZValue(5);
    m_robot->setTargetVisualPx(96);
    m_robot->setFPS(6);
    m_robot->initDefaultAnimations(6,3,6);
    m_pxLifeBar = QPixmap(":/armor.png");
    if (m_pxLifeBar.isNull()) {
        QImage img(200,20,QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(30,30,50,255));
        m_pxLifeBar = QPixmap::fromImage(img);
    }


    QPixmap doorPx(":/door.png");
    if (doorPx.isNull()) {
        QImage img(32,48,QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(90,160,90,255));
        doorPx = QPixmap::fromImage(img);
    }
    for (int i=0;i<4;++i) {
        auto* d = new Door(i+1, doorPx);
        d->setInteractRadius(80);
        d->setZValue(1);
        m_scene->addItem(d);
        m_doors.push_back(d);
    }
    m_topics = {"Arte", "Politica", "Historia", "Ciencia"};
    for (int i = 0; i < m_doors.size() && i < m_topics.size(); ++i) {
        m_doors[i]->setObjectName(m_topics[i]);
    }


    m_ship = new Spaceship();
    m_scene->addItem(m_ship);
    m_ship->setZValue(4);
    m_ship->loadFrames({
        ":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
        ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"
    });
    m_ship->setTargetHeightPx(70);
    m_ship->startIdle(6);

    {
        {
            QPixmap screenPx(":/rouletteScreen.png");
            if (screenPx.isNull()) {
                QImage img(300,150,QImage::Format_ARGB32_Premultiplied);
                img.fill(QColor(12,18,48));
                QPainter p(&img);
                p.setPen(QPen(QColor("#8aa6c1"), 4));
                p.drawRect(img.rect().adjusted(4,4,-4,-4));
                p.end();
                screenPx = QPixmap::fromImage(img);
            }

            m_roulettePx = screenPx;

            m_roulette = new QGraphicsPixmapItem(screenPx);
            m_scene->addItem(m_roulette);
            m_roulette->setZValue(50);
            m_roulette->setTransformationMode(Qt::FastTransformation);

            m_roulette->setOffset(-screenPx.width()/2.0, -screenPx.height()/2.0);
        }


    }
    createSpinButton();
    createRouletteUI();
    connect(&m_spinTimer, &QTimer::timeout, this, &Level2Screen::spinStep);
    m_spinTimer.setInterval(70);

    connect(&m_input, &QTimer::timeout, this, &Level2Screen::tickInput);
    m_input.setInterval(16);
}

void Level2Screen::onEnter(GameView* view)
{
    view->setScene(m_scene);

    if (m_robot) m_robot->attachToExternalTicker(m_scene->ticker());
    if (m_ship)  m_ship ->attachToExternalTicker(m_scene->ticker());
    rebuildLivesHUD();
    onResize(view->viewport()->size());
    m_input.start();

    checkCycleOutcome();

    if (m_pendingOutcomeLives != -1) {
        evaluateLivesOutcome();
    }

}

void Level2Screen::onExit()
{
    m_input.stop();
    if (m_robot) m_robot->detachExternalTicker();
    if (m_ship)  m_ship ->detachExternalTicker();
}

void Level2Screen::onResize(const QSize& sz)
{
    if (sz.width()<=0 || sz.height()<=0) return;

    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());

    const QRectF r = m_scene->sceneRect();

    constexpr double kLeftMargin   = 70.0;
    constexpr double kRightMargin  = 70.0;
    constexpr double kGroundMargin = 2.0;
    constexpr double kRobotLift    = 82;
    constexpr double kBandUpPx     = 140.0;
    constexpr double kBandDownPx   = 18.0;

    if (m_robot) {
        const double w = m_robot->pixmap().width() * std::abs(m_robot->scale());
        const double h = m_robot->pixmap().height()* std::abs(m_robot->scale());
        const double x = r.left() + kLeftMargin + w/2.0;
        const double ySuelo = r.bottom() - kGroundMargin - h/2.0;
        const double ySpawn = ySuelo - kRobotLift;
        m_robot->setPos(x, ySpawn);

        m_bandTopY    = ySuelo - kBandUpPx;
        m_bandBottomY = ySuelo + kBandDownPx;
    }

    if (!m_doors.empty()) {
        constexpr double kDoorHeightPx = 110.0;
        constexpr double kDoorLift     = 50;

        const double usableLeft  = r.left()  + kLeftMargin  + 160.0;
        const double usableRight = r.right() - kRightMargin -  40.0;
        const double span = usableRight - usableLeft;
        const int N = int(m_doors.size());

        for (int i = 0; i < N; ++i) {
            Door* d = m_doors[i];
            if (!d || d->pixmap().isNull()) continue;

            const double scale = kDoorHeightPx / double(d->pixmap().height());
            d->setScale(scale);
            d->setTransformationMode(Qt::FastTransformation);
            d->setZValue(1);

            const double dh     = d->pixmap().height() * std::abs(d->scale());
            const double ySuelo = r.bottom() - 2.0 - dh/2.0;

            const double x = usableLeft + (span * (i + 0.5) / N);
            d->setPos(x, ySuelo - kDoorLift);
        }
        rebuildLivesHUD();
    }

    if (m_ship && m_robot) {
        QPointF robotPos = m_robot->pos();
        m_ship->setTargetHeightPx(70);
        m_ship->setPos(robotPos.x() + 20, robotPos.y()+10);
    }


    if (m_roulette) {

        const qreal rightMargin = 24.0;
        const qreal topMargin   = 24.0;

        const qreal maxW = qMin<qreal>( r.width()  * 0.30, 560.0 );
        const qreal maxH = qMin<qreal>( r.height() * 0.32, 380.0 );

        const qreal baseW = qMax(1, m_roulettePx.width());
        const qreal baseH = qMax(1, m_roulettePx.height());
        qreal sx = maxW / baseW;
        qreal sy = maxH / baseH;
        qreal scale = qMin(sx, sy);

        if (scale < 0.25) scale = 0.25;
        if (scale > 3.50) scale = 3.50;

        m_roulette->setScale(scale);

        const qreal visW = baseW * scale;
        const qreal visH = baseH * scale;

        const qreal cx = r.right() - rightMargin - visW/2.0;
        const qreal cy = r.top()   + topMargin   + visH/1.85;
        if (m_outcomeVisible) showOutcomeOverlay(m_outText ? m_outText->toHtml() : QString());

        m_roulette->setPos(cx, cy);
        layoutSpinButton();

        positionRouletteUI();
    }



}
void Level2Screen::onKeyPress(int key)
{
    m_keys.insert(key);
    if (m_robot) m_robot->noteUserActivity();

    if (m_outcomeVisible) {
        if (isMovementKey(key)) {
            hideOutcomeOverlay();
            return;
        } else {
            return;
        }
    }


    if (key == Qt::Key_E) {

        if (m_isNearSpinBtn && !m_rouletteActive && !m_allowRoulette) {
            if (m_scene) m_scene->showHintText("La ruleta está deshabilitada.", m_spinBtn->pos()+QPointF(0,-60));
            return;
        }

        if (handleDoorInteraction()) return;


        if (m_isNearSpinBtn && !m_rouletteActive) {
            m_rouletteActive = true;
            m_scene->hideHintText();

            QString cand[4];
            int n = 0;
            if (!s_playedArte)     cand[n++] = "Arte";
            if (!s_playedPolitica) cand[n++] = "Politica";
            if (!s_playedHistoria) cand[n++] = "Historia";
            if (!s_playedCiencia)  cand[n++] = "Ciencia";

            if (n == 0) {
                resetPlayedFlags();
                cand[0] = "Arte"; cand[1] = "Politica"; cand[2] = "Historia"; cand[3] = "Ciencia";
                n = 4;
            }

            int pick = QRandomGenerator::global()->bounded(n);
            QString chosen = cand[pick];

            m_finalIndex = m_topics.indexOf(chosen);
            if (m_finalIndex < 0) m_finalIndex = 0;

            int cycles   = QRandomGenerator::global()->bounded(10, 18);
            m_stepsLeft  = cycles * m_topics.size() + m_finalIndex;


            if (m_ruTxt) {
                m_ruTxt->setDefaultTextColor(UiTheme::text());
                m_ruTxt->setPlainText("...");
            }
            if (m_ruBG)  m_ruBG->setVisible(true);
            if (m_ruTxt) m_ruTxt->setVisible(true);
            positionRouletteUI();

            m_spinIndex  = 0;
            m_spinTimer.setInterval(70);
            m_spinTimer.start();
            return;
        }
    }

    if (key == Qt::Key_E && m_canTravelToMap && m_isNearShip) {
        emit requestScreenChange("LevelMap");
        return;
    }

    if (key == Qt::Key_Escape) {
        emit requestScreenChange("Level1");
        return;
    }

    if (m_robot) {
        bool movingKey = (key == Qt::Key_A || key == Qt::Key_D ||
                          key == Qt::Key_Left || key == Qt::Key_Right);
        if (movingKey && !m_wasMoving) {
            m_robot->setState(Robot::State::Run, true);
            m_wasMoving = true;
        }
    }
}

void Level2Screen::spinStep()
{
    if (--m_stepsLeft > 0) {
        m_spinIndex = (m_spinIndex + 1) % m_topics.size();
        if (m_ruTxt) {
            m_ruTxt->setDefaultTextColor(UiTheme::text());
            m_ruTxt->setPlainText(m_topics[m_spinIndex]);
        }
        positionRouletteUI();

        if (m_stepsLeft < 15) {
            m_spinTimer.setInterval(m_spinTimer.interval() + 25);
        }
        return;
    }

    const QString result = m_topics[m_finalIndex];

    if (m_ruTxt) {
        m_ruTxt->setDefaultTextColor(UiTheme::accentGold());
        m_ruTxt->setPlainText(result);
        positionRouletteUI();
    }

    if (m_selectedDoor) {
        m_selectedDoor->highlight(false);
        m_selectedDoor = nullptr;
    }
    for (Door* d : m_doors) {
        if (d && d->objectName() == result) {
            d->highlight(true);
            m_selectedDoor = d;
            break;
        }
    }

    m_spinTimer.stop();
    QTimer::singleShot(2000, this, [this]() {
        if (m_ruBG)  m_ruBG->setVisible(false);
        if (m_ruTxt) m_ruTxt->setVisible(false);
        m_rouletteActive = false;
    });
}


void Level2Screen::onKeyRelease(int key)
{
    m_keys.remove(key);
    if (m_robot) {
        bool any = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left) ||
                   m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right) ||
                   m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up) ||
                   m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down);
        if (!any && m_wasMoving) {
            m_robot->setState(Robot::State::Idle, true);
            m_wasMoving = false;
        }
    }
}

void Level2Screen::tickInput()
{
    if (!m_robot || !m_scene) return;

    bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
    bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);

    bool moving = false;
    const double speed = 2.6;
    const QRectF r = m_scene->sceneRect();
    const double margin = 40.0;

    QPointF pos = m_robot->pos();
    QPointF target = pos;

    if (left)  {
        m_robot->setFacing(Robot::Facing::Left);
        target.setX(std::max(r.left() + margin, pos.x() - speed));
        moving = true;
    }
    if (right) {
        m_robot->setFacing(Robot::Facing::Right);
        target.setX(std::min(r.right() - margin, pos.x() + speed));
        moving = true;
    }

    target.setY(pos.y());

    if (target != m_robot->pos())
        m_robot->setPos(target);

    if (moving != m_wasMoving) {
        m_robot->setState(moving ? Robot::State::Run : Robot::State::Idle, true);
        m_wasMoving = moving;
    }
    m_isNearSpinBtn = false;
    if (m_robot && m_spinBtn) {
        const qreal dx = std::abs(m_robot->pos().x() - m_spinBtn->pos().x());
        const qreal dy = std::abs(m_robot->pos().y() - m_spinBtn->pos().y());
        m_isNearSpinBtn = (std::hypot(dx, dy) < 60.0);
    }

    m_isNearShip = false;
    if (m_canTravelToMap && m_robot && m_ship) {
        const qreal dx = std::abs(m_robot->pos().x() - m_ship->pos().x());
        const qreal dy = std::abs(m_robot->pos().y() - m_ship->pos().y());
        m_isNearShip = (std::hypot(dx, dy) < 70.0);

        if (m_isNearShip) {
            m_scene->showHintText("Presiona E para viajar al mapa",
                                  m_ship->pos() + QPointF(0, -80));
        }
    }

    const bool uiVisible = (m_ruBG && m_ruBG->isVisible());
    if (!m_isNearShip && !m_rouletteActive && !uiVisible) {
        m_nearDoor = nullptr;
        Door* best = nullptr;
        double bestDx = 1e9;
        const QPointF rp = m_robot ? m_robot->pos() : QPointF();

        for (Door* d : m_doors) {
            if (!d || !d->isOpen() || d->pixmap().isNull()) continue;
            const double dx = std::abs(d->pos().x() - rp.x());
            if (dx < bestDx) { bestDx = dx; best = d; }
        }

        if (best && bestDx <= m_doorInteractRadius) {
            m_nearDoor = best;
            m_scene->showHintText("Presiona E para entrar",
                                  best->pos() + QPointF(0, -80));
        } else {
            if (!m_isNearShip) m_scene->hideHintText();
        }
    } else if (!m_isNearShip) {
        m_scene->hideHintText();
        m_nearDoor = nullptr;
    }





}

void Level2Screen::createRouletteUI()
{
    if (!m_scene) return;

    if (!m_ruBG) {
        m_ruBG = m_scene->addRect(QRectF(0,0,250,34),
                                  QPen(UiTheme::panelStroke(), 1),
                                  QBrush(UiTheme::panelBg()));
        m_ruBG->setZValue(120);
        m_ruBG->setVisible(false);
    }
    if (!m_ruTxt) {
        m_ruTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_ruTxt->setDefaultTextColor(UiTheme::text());
        m_ruTxt->setZValue(121);
        m_ruTxt->setVisible(false);

        m_ruTxt->setTextWidth(-1);
        QTextOption opt; opt.setWrapMode(QTextOption::NoWrap);
        m_ruTxt->document()->setDefaultTextOption(opt);
        m_ruTxt->document()->setDocumentMargin(0);

        UiTheme::applyGlow(m_ruTxt);
    }


}

void Level2Screen::positionRouletteUI()
{
    if (!m_roulette || !m_ruBG || !m_ruTxt) return;

    const QSizeF  pxSize = m_roulettePx.size();
    const QPointF off    = m_roulette->offset();
    const QRectF  localRect(off, pxSize);
    const QRectF  panel  = m_roulette->mapRectToScene(localRect);

    const qreal insetX = panel.width()  * 0.14;
    const qreal insetY = panel.height() * 0.18;
    const QRectF glass = panel.adjusted(+insetX, +insetY, -insetX, -insetY);

    QPointF center = glass.center();
    center.ry() -= glass.height() * 0.45;

    const qreal fixedW = qMin<qreal>(260.0, glass.width() * 0.90);
    m_ruTxt->adjustSize();
    const QRectF tb = m_ruTxt->boundingRect();
    const qreal padX = 24.0, padY = 10.0;
    const qreal fixedH = qMax<qreal>(tb.height() + 2*padY, 34.0);

    m_ruBG->setRect(QRectF(-fixedW/2.0, -fixedH/2.0, fixedW, fixedH));
    m_ruBG->setPos(center);

    m_ruTxt->setPos(center - QPointF(tb.width()/2.0, tb.height()/2.0));

    m_ruBG->setZValue(120);
    m_ruTxt->setZValue(121);
}





void Level2Screen::updateDoorProximityAndHint()
{
    m_nearDoor = nullptr;

    if (!m_robot || m_doors.empty()) {
        m_scene->hideHintText();
        return;
    }

    Door* best = nullptr;
    double bestDx = 1e9;
    const QPointF rp = m_robot->pos();

    for (Door* d : m_doors) {
        if (!d || !d->isOpen() || d->pixmap().isNull()) continue;
        const double dx = std::abs(d->pos().x() - rp.x());
        if (dx < bestDx) { bestDx = dx; best = d; }
    }

    if (best && bestDx <= m_doorInteractRadius) {
        m_nearDoor = best;
        m_scene->showHintText("Presiona E para entrar",
                              best->pos() + QPointF(0, -80));
    } else {
        m_scene->hideHintText();
    }
}

bool Level2Screen::handleDoorInteraction()
{
    if (!m_nearDoor) return false;

    if (!m_allowRoulette) {
        if (m_scene) m_scene->showHintText("No puedes entrar ahora.", m_nearDoor->pos()+QPointF(0,-80));
        return false;
    }

    const QString played = m_nearDoor->objectName();
    if      (played == "Arte")     s_playedArte     = true;
    else if (played == "Politica") s_playedPolitica = true;
    else if (played == "Historia") s_playedHistoria = true;
    else if (played == "Ciencia")  s_playedCiencia  = true;

    m_scene->hideHintText();
    const QString route = QString("Door%1").arg(m_nearDoor->id());
    emit requestScreenChange(route);
    return true;
}


QString Level2Screen::topicToScreen(const QString& topic) const
{
    if (topic.compare("Arte", Qt::CaseInsensitive)     == 0) return "LevelArte";
    if (topic.compare("Politica", Qt::CaseInsensitive) == 0) return "LevelPolitica";
    if (topic.compare("Historia", Qt::CaseInsensitive) == 0) return "LevelHistoria";
    if (topic.compare("Ciencia", Qt::CaseInsensitive)  == 0) return "LevelCiencia";
    return QString();
}

void Level2Screen::setLives(int lives) {
    if (lives < 0) lives = 0;
    if (lives > 4) lives = 4;
    if (m_lives == lives) return;
    m_lives = lives;
    rebuildLivesHUD();
}

void Level2Screen::rebuildLivesHUD() {
    if (!m_scene || m_pxLifeBar.isNull()) return;


    constexpr int kFrameCount = 5;
    const int kIndexForLives[5] = { 4, 3, 2, 1, 0 };



    const int sheetW = m_pxLifeBar.width();
    const int sheetH = m_pxLifeBar.height();
    const int frameW = sheetW / kFrameCount;
    const int frameH = sheetH;

    if (!m_lifeBarItem) {
        m_lifeBarItem = new QGraphicsPixmapItem();
        m_lifeBarItem->setZValue(1000);
        m_lifeBarItem->setTransformationMode(Qt::FastTransformation);
        m_scene->addItem(m_lifeBarItem);
    }

    int frameIndex = kIndexForLives[std::clamp(m_lives, 0, 4)];
    if (frameIndex < 0) frameIndex = 0;
    if (frameIndex >= kFrameCount) frameIndex = kFrameCount - 1;

    QPixmap frame = m_pxLifeBar.copy(frameIndex * frameW, 0, frameW, frameH);
    m_lifeBarItem->setPixmap(frame);

    const QRectF R = m_scene->sceneRect();
    m_lifeBarItem->setPos(std::floor(R.left()+12), std::floor(R.top()+12));
    m_lifeBarItem->setScale(2);
}
void Level2Screen::createSpinButton()
{
    if (m_spinBtn) return;

    QPixmap px(":/spin_button.png");
    if (px.isNull()) {
        QImage img(24,24,QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setBrush(QColor("#41d392"));
        p.setPen(QPen(QColor("#1b6e53"), 2));
        p.drawEllipse(QRectF(2,2,20,20));
        p.end();
        px = QPixmap::fromImage(img);
    }

    m_spinBtn = new QGraphicsPixmapItem(px);
    m_spinBtn->setZValue(9);
    m_spinBtn->setTransformationMode(Qt::FastTransformation);
    m_scene->addItem(m_spinBtn);

    layoutSpinButton();
}

void Level2Screen::layoutSpinButton()
{
    if (!m_spinBtn || !m_scene) return;

    const QRectF R = m_scene->sceneRect();

    if (m_spinBtn->offset().isNull()) {
        m_spinBtn->setOffset(-m_spinBtn->pixmap().width()  / 2.0,
                             -m_spinBtn->pixmap().height() / 2.0);
    }

    m_spinBtn->setScale(0.30);
    m_spinBtn->setZValue(9);
    m_spinBtn->setTransformationMode(Qt::FastTransformation);

    const qreal bw = m_spinBtn->pixmap().width()  * m_spinBtn->scale();
    const qreal bh = m_spinBtn->pixmap().height() * m_spinBtn->scale();

    const qreal marginX = 18.0;
    const qreal marginY = 25;

    const qreal cx = R.right()  - marginX - bw / 2.0;
    const qreal cy = R.bottom() - marginY - bh / 2.0;

    m_spinBtn->setPos(cx, cy);
}

void Level2Screen::evaluateLivesOutcome()
{
    if (m_pendingOutcomeLives >= 1) {
        QString html = QString(
                           "<div style='text-align:center'>"
                           "<h2>¡Buen trabajo!</h2>"
                           "<p>En este ciclo obtuviste <b>%1 vida%2</b>.</p>"
                           "<p><i>Acércate a la nave y presiona <b>E</b> para viajar al mapa.</i></p>"
                           "<p style='opacity:.8'>Pulsa una tecla de movimiento para continuar...</p>"
                           "</div>"
                           ).arg(m_pendingOutcomeLives).arg(m_pendingOutcomeLives==1 ? "" : "s");

        showOutcomeOverlay(html);

    } else {
        QString html =
            "<div style='text-align:center'>"
            "<h2>Intento fallido</h2>"
            "<p>No conseguiste vidas en los 4 minijuegos.</p>"
            "<p><i>La ruleta se reinició. Gírala para reintentar el ciclo.</i></p>"
            "<p style='opacity:.8'>Pulsa una tecla de movimiento para continuar...</p>"
            "</div>";

        showOutcomeOverlay(html);
    }
}



bool Level2Screen::isMovementKey(int key) const {
    return key==Qt::Key_W || key==Qt::Key_A || key==Qt::Key_S || key==Qt::Key_D
           || key==Qt::Key_Up || key==Qt::Key_Down || key==Qt::Key_Left || key==Qt::Key_Right;
}

void Level2Screen::showOutcomeOverlay(const QString& html) {
    const QRectF R = m_scene->sceneRect();

    if (!m_outRect) {
        m_outRect = m_scene->addRect(R, QPen(Qt::NoPen), QBrush(QColor(0,0,0,180)));
        m_outRect->setZValue(200);
    } else { m_outRect->setRect(R); m_outRect->setVisible(true); }

    if (!m_outText) {
        m_outText = m_scene->addText("", UiTheme::fontLarge(true));
        m_outText->setDefaultTextColor(UiTheme::text());
        m_outText->setZValue(201);
        UiTheme::applyGlow(m_outText, UiTheme::accent(), 18.0);
    }
    m_outText->setHtml(html);
    QRectF t = m_outText->boundingRect();
    m_outText->setPos(R.center().x() - t.width()/2.0, R.center().y() - t.height()/2.0);

    m_outcomeVisible = true;
    m_scene->hideHintText();
}

void Level2Screen::hideOutcomeOverlay() {
    m_outcomeVisible = false;
    if (m_outRect) m_outRect->setVisible(false);
    if (m_outText) m_outText->setVisible(false);
}

void Level2Screen::checkCycleOutcome()
{
    const bool allPlayed = (s_playedArte && s_playedPolitica && s_playedHistoria && s_playedCiencia);

    if (!allPlayed) { m_pendingOutcomeLives = -1; return; }

    if (s_cycleLivesTotal >= 1) {
        m_pendingOutcomeLives = s_cycleLivesTotal;
        m_allowRoulette = false;
        m_canTravelToMap = true;

        emit unlockPlanet("Mars");
    } else {
        m_pendingOutcomeLives = 0;
        m_allowRoulette = true;
        m_canTravelToMap = false;
        resetPlayedFlags();
        s_cycleLivesTotal = 0;
    }
}

void Level2Screen::onMiniReturnedAddCycleLives(int delta)
{
    if (delta < 0) delta = 0;
    s_cycleLivesTotal += delta;
}

