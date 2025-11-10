#include "level_arte_screen.h"
#include "gameview.h"
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QDebug>
#include <QPainter>
#include <QRandomGenerator>
#include "game_theme.h"

LevelArteScreen::LevelArteScreen(QObject* parent)
    : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/Starry Peaks.png"));
    m_scene->addItem(m_bg);

    m_pxMeteor = QPixmap(":/spr_meteor_small.png");
    if (m_pxMeteor.isNull()) {
        QImage img(48,48,QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(180,100,40));
        m_pxMeteor = QPixmap::fromImage(img);
    }
    m_pxExplosion = QPixmap(":/explosion.png");
    if (m_pxExplosion.isNull()) {
        QImage img(64,64,QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 240, 120, 220));
        p.drawEllipse(QRect(0,0,64,64));
        p.end();
        m_pxExplosion = QPixmap::fromImage(img);
    }

    connect(&m_timer, &QTimer::timeout, this, &LevelArteScreen::tick);
    m_timer.setInterval(16);

    setupQuestions();
}

LevelArteScreen::~LevelArteScreen() {}

void LevelArteScreen::onEnter(GameView* view)
{
    view->setScene(m_scene);

    if (view && view->viewport()) onResize(view->viewport()->size());

    if (!m_ship) {
        m_ship = new Spaceship();
        m_scene->addItem(m_ship);
        m_ship->setZValue(80);
        m_ship->loadFrames({
            ":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
            ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"
        });
        m_ship->setTargetHeightPx(80);
        m_ship->startIdle(6);
        m_ship->attachToExternalTicker(m_scene->ticker());
    }

    const QRectF R = m_scene->sceneRect();
    if (m_ship) m_ship->setPos(R.left()+100, R.center().y());

    m_score  = 0;
    m_correctThisRun = 0;
    m_totalThisRun   = m_qQueue.size();
    m_awardedLife    = false;

    m_gameOver = false;
    m_won      = false;

    m_showingInstructions = true;
    m_gameActive = false;
    m_questionNumber = 0;
    m_hasCurrent = false;

    showInstructions();
    m_timer.start();
}

void LevelArteScreen::onExit()
{
    m_timer.stop();
    if (m_ship) m_ship->detachExternalTicker();
}

void LevelArteScreen::onResize(const QSize& sz)
{
    if (!m_scene || sz.width()<=0 || sz.height()<=0) return;
    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
}

// ================== input ==================
void LevelArteScreen::onKeyPress(int key)
{
    m_keys.insert(key);

    if (m_showingInstructions) {
        const bool move = (key==Qt::Key_A || key==Qt::Key_D ||
                           key==Qt::Key_Left || key==Qt::Key_Right ||
                           key==Qt::Key_W || key==Qt::Key_S ||
                           key==Qt::Key_Up || key==Qt::Key_Down);
        if (key==Qt::Key_Return || key==Qt::Key_Enter || key==Qt::Key_Space || move) {
            hideInstructions();
            startAfterInstructions();
            return;
        }
    }

    // Disparo
    if (key == Qt::Key_Space && m_ship) {
        const double w = m_ship->pixmap().width() * std::abs(m_ship->scale());
        QPointF bulletPos = m_ship->pos() + QPointF(+w/2.0, 0.0);
        Bullet* b = new Bullet(bulletPos);
        m_scene->addItem(b);
    }

    if (key == Qt::Key_Escape) {
        emit requestScreenChange("Level2");
        return;
    }
}

void LevelArteScreen::onKeyRelease(int key)
{
    m_keys.remove(key);
}

void LevelArteScreen::tick()
{
    const QRectF R = m_scene->sceneRect();
    if (m_showingInstructions || !m_gameActive) {
        return;
    }

    if (m_ship) {
        QPointF p = m_ship->pos();
        if (m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left))  p.rx() -= 5;
        if (m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right)) p.rx() += 5;
        if (m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up))    p.ry() -= 5;
        if (m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down))  p.ry() += 5;

        p.setX(qBound(R.left()+20.0, p.x(), R.right()-20.0));
        p.setY(qBound(R.top()+40.0,  p.y(), R.bottom()-40.0));
        m_ship->setPos(p);
    }

    for (QGraphicsItem* it : m_scene->items()) {
        if (auto* b = dynamic_cast<Bullet*>(it)) {
            b->moveBy(b->vx, 0);
            if (b->x() > R.right()+40.0) { delete b; continue; }
        }
    }

    QList<Meteor*> meteors;
    for (QGraphicsItem* it : m_scene->items())
        if (auto* m = dynamic_cast<Meteor*>(it)) meteors << m;

    for (Meteor* m : meteors) {
        m->moveBy(m->vx, m->vy);
        if (m->x() < R.left()-80.0) {
            delete m;
        }
    }

    bool anyMeteorLeft = false;
    for (QGraphicsItem* it : m_scene->items())
        if (dynamic_cast<Meteor*>(it)) { anyMeteorLeft = true; break; }

    if (!anyMeteorLeft && m_pendingSpawns == 0) {
        spawnQuestionWave();
        return;
    }

    checkShipCollisions();

    checkBulletCollisions();
}

void LevelArteScreen::setupQuestions()
{
    const QList<Question> list = {
        {"Uno de los siguientes personajes fue el encargado de pintar la capilla Sixtina:",
         {"Miguel Ángel","Donatello","Leonardo Da Vinci","Francis Bacon"}, 0},
        {"Genio del renacimiento que esculpió el Moisés, el David y la Pietá:",
         {"Miguel Ángel Buonarroti","Leonardo Da Vinci","Rafael Sanzio","Galileo Galilei"}, 0},
        {"Durante el renacimiento el estilo artístico dominante fue el:",
         {"El Gótico","El Barroco","El Clasicismo","El Romanticismo"}, 1},
        {"Durante el renacimiento surge una nueva visión del hombre llamada:",
         {"Antropocentrismo","Humanismo","Paradigma antropológico","Teocentrismo"}, 1},
        {"Cuatro genios del renacimiento fueron llevados al cine como:",
         {"Las tortugas ninjas","Los caballeros del Zodiaco","Los cuatro fantásticos","Attack on Titan"}, 0}
    };

    m_qQueue.clear();
    for (const Question& q : list) m_qQueue.enqueue(q);

}

void LevelArteScreen::spawnQuestionWave()
{
    if (m_feedbackTxt) {
        m_feedbackTxt->hide();
    }

    if (m_qQueue.isEmpty()) {
        const bool allCorrect = (m_correctThisRun == m_totalThisRun);
        endGame(allCorrect);
        return;
    }

    m_waveId++;

    QList<QGraphicsItem*> toDelete;
    for (QGraphicsItem* it : m_scene->items()) {
        if (dynamic_cast<Meteor*>(it) || dynamic_cast<Bullet*>(it)) toDelete << it;
    }
    for (QGraphicsItem* it : toDelete) delete it;

    if (m_qText) { delete m_qText; m_qText = nullptr; }

    m_currentQ   = m_qQueue.dequeue();
    m_hasCurrent = true;
    m_questionNumber++;

    m_pendingSpawns = m_currentQ.options.size();

    const QRectF R = m_scene->sceneRect();

    m_qText = new QGraphicsTextItem(
        QString("Shoot Meteors — %1. %2").arg(m_questionNumber).arg(m_currentQ.text));
    m_qText->setDefaultTextColor(UiTheme::text());
    m_qText->setFont(UiTheme::fontLarge(true));
    m_qText->setTextWidth(R.width() - 80.0);
    m_qText->setPos(R.left() + 40, R.top() + 20);
    m_qText->setZValue(100);
    UiTheme::applyGlow(m_qText);
    m_scene->addItem(m_qText);

    const int N = m_currentQ.options.size();
    const int thisWave = m_waveId;
    for (int i = 0; i < N; ++i) {
        int baseDelay = 280 * i;
        int jitter    = QRandomGenerator::global()->bounded(61);
        int delayMs   = baseDelay + jitter;

        QTimer::singleShot(delayMs, m_scene, [this, R, i, thisWave]() {
            if (thisWave != m_waveId) return;
            addMeteorOption(R, m_currentQ, i);
        });
    }
}



void LevelArteScreen::addMeteorOption(const QRectF& R,
                                      const Question& q, int optIdx)
{
    bool ok = (optIdx == q.correct);
    auto* m = new Meteor(m_pxMeteor, q.options[optIdx], ok);

    const int N = q.options.size();
    const double yTop    = R.top() + 150.0;
    const double yBottom = R.bottom() - 180.0;
    const double laneY   = yTop + (yBottom - yTop) * (optIdx + 0.5) / N;
    m->vy = 0.0;

    int   jitterX = QRandomGenerator::global()->bounded(40);
    double x      = R.right() + 80.0 + (90.0 * optIdx) + jitterX;
    double y      = laneY;
    m->setPos(x, y);

    int dvxi = QRandomGenerator::global()->bounded(3);   // 0..2
    m->vx    = -(1.4 + dvxi * 0.1);                      // -1.4..-1.6

    m_scene->addItem(m);
    if (m_pendingSpawns > 0) --m_pendingSpawns;

    bool overl = true;
    int guard = 0;
    while (overl && guard < 10) {
        overl = false;
        for (QGraphicsItem* it : m_scene->items()) {
            if (auto* other = dynamic_cast<Meteor*>(it)) {
                if (other == m) continue;
                if (m->collidesWithItem(other)) {
                    overl = true;
                    m->setX(m->x() + 40.0);
                    break;
                }
            }
        }
        guard++;
    }
}



void LevelArteScreen::checkBulletCollisions()
{
    QList<QGraphicsItem*> bullets;
    for (QGraphicsItem* it : m_scene->items())
        if (dynamic_cast<Bullet*>(it)) bullets << it;

    for (QGraphicsItem* b : bullets) {
        QList<QGraphicsItem*> hits = b->collidingItems();
        for (QGraphicsItem* h : hits) {
            if (auto* m = dynamic_cast<Meteor*>(h)) {
                const bool correct = m->isCorrect;
                const QPointF boomPos = m->pos();

                auto* boom = new Explosion(m_pxExplosion, boomPos);
                m_scene->addItem(boom);
                QTimer::singleShot(180, m_scene, [boom]() {
                    if (boom && boom->scene()) delete boom;
                });

                if (m && m->scene()) delete m;
                if (b && b->scene()) delete b;

                if (correct) {
                    m_score += 10;
                    m_correctThisRun++;
                }

                showFeedback(correct);

                QTimer::singleShot(180, m_scene, [this]() {
                    spawnQuestionWave();
                });

                return;
            }
        }
    }
}
void LevelArteScreen::checkShipCollisions()
{
    if (!m_ship || !m_scene || !m_gameActive || m_gameOver) return;

    QList<Meteor*> meteors;
    for (QGraphicsItem* it : m_scene->items())
        if (auto* m = dynamic_cast<Meteor*>(it)) meteors << m;

    for (Meteor* m : meteors) {
        if (!m) continue;

        if (m_ship->collidesWithItem(m)) {
            const QPointF boomPos = m_ship->pos();
            auto* boom = new Explosion(m_pxExplosion, boomPos);
            m_scene->addItem(boom);
            QTimer::singleShot(180, m_scene, [boom]() {
                if (boom && boom->scene()) delete boom;
            });

            if (m && m->scene()) delete m;

            if (m_ship) m_ship->setVisible(false);

            endGame(false);
            return;
        }
    }
}


void LevelArteScreen::showInstructions()
{
    const QRectF R = m_scene->sceneRect();
    const qreal boxW = 560, boxH = 190;

    if (!m_instrBG) {
        m_instrBG = m_scene->addRect(
            QRectF(0,0,boxW,boxH),
            QPen(QColor(255,255,255,230),1),
            QBrush(QColor(0,0,0,200))
            );
        m_instrBG->setZValue(300);
    }
    if (!m_instrTxt) {
        m_instrTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_instrTxt->setDefaultTextColor(UiTheme::text());
        m_instrTxt->setZValue(301);
        UiTheme::applyGlow(m_instrTxt);
    }

    const QString html =
        "<div style='font-size:18px;margin-bottom:4px'><b><span style=\"color:#00E5FF\">ARTE — Instrucciones</span></b></div>"
        "<div>• Mueve la nave con <b>W/A/S/D</b></div>"
        "<div>• Dispara con <b>SPACE</b>.</div>"
        "<div>• Destruye el meteorito con la <b>respuesta correcta</b> (texto encima).</div>"
        "<div>• Si te golpea un meteorito → <span style='color:#FF6347'><b>PIERDES!!</b></span></div>";

    const qreal boxX = R.center().x() - boxW/2.0;
    const qreal boxY = R.center().y() - boxH * 0.65;

    m_instrBG->setRect(0,0,boxW,boxH);
    m_instrBG->setPos(boxX, boxY);

    m_instrTxt->setHtml(html);
    m_instrTxt->setTextWidth(boxW - 30);
    m_instrTxt->setPos(boxX + 15, boxY + 10);

    m_instrBG->setVisible(true);
    m_instrTxt->setVisible(true);
}

void LevelArteScreen::hideInstructions()
{
    if (m_instrBG)  m_instrBG->setVisible(false);
    if (m_instrTxt) m_instrTxt->setVisible(false);
    m_showingInstructions = false;
}

void LevelArteScreen::startAfterInstructions()
{
    m_gameActive = true;
    spawnQuestionWave();
}

void LevelArteScreen::showFeedback(bool correct)
{
    if (!m_scene) return;
    if (!m_feedbackTxt) {
        m_feedbackTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_feedbackTxt->setZValue(500);
        UiTheme::applyGlow(m_feedbackTxt);
    }
    m_feedbackTxt->setDefaultTextColor(correct ? UiTheme::accent() : QColor("#FF6347"));
    m_feedbackTxt->setPlainText(correct ? "¡Correcta!" : "Incorrecta");

    const QRectF R = m_scene->sceneRect();
    m_feedbackTxt->setPos(R.center().x() - m_feedbackTxt->boundingRect().width()/2.0,
                          R.top() + 60);
    m_feedbackTxt->show();

    QTimer::singleShot(2500, m_scene, [this]{
        if (!m_gameOver && m_feedbackTxt) m_feedbackTxt->hide();
    });
}

void LevelArteScreen::endGame(bool won)
{
    if (m_gameOver) return;
    m_gameOver   = true;
    m_gameActive = false;
    m_won        = won;

    if (m_feedbackTxt) m_feedbackTxt->hide();


    // Panel final
    if (!m_resultBG) {
        m_resultBG = m_scene->addRect(QRectF(0,0,520,180),
                                      QPen(QColor(255,255,255,230),1),
                                      QBrush(QColor(0,0,0,200)));
        m_resultBG->setZValue(800);
    }
    if (!m_resultTxt) {
        m_resultTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_resultTxt->setZValue(801);
        UiTheme::applyGlow(m_resultTxt);
    }

    const QRectF R = m_scene->sceneRect();
    const qreal W = 520, H = 180;
    const qreal bx = R.center().x() - W/2.0;
    const qreal by = R.center().y() - H/2.0;

    m_resultBG->setRect(0,0,W,H);
    m_resultBG->setPos(bx, by);
    m_resultBG->show();

    m_resultTxt->setDefaultTextColor(won ? UiTheme::accent() : QColor("#FF6347"));
    m_resultTxt->setPlainText(won ? "¡GANASTE!" : "PERDISTE");
    m_resultTxt->setPos(bx + (W - m_resultTxt->boundingRect().width())/2.0,
                        by + 24);
    m_resultTxt->show();

    if (won && !m_awardedLife) {
        emit requestAddLife(1);
        m_awardedLife = true;
    }


    emit quizFinished(m_correctThisRun);

    QTimer::singleShot(2500, m_scene, [this]{
        emit requestScreenChange("Level2");
    });
}
