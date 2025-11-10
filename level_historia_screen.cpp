#include "level_historia_screen.h"
#include "gameview.h"
#include <QRandomGenerator>
#include <QtMath>

static constexpr int kTickMs = 16;
static constexpr int kFeedbackMs = 2200;

LevelHistoriaScreen::LevelHistoriaScreen(QObject* parent)
    : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/BackGround.png"));
    m_scene->addItem(m_bg);

    // Nave
    m_ship = new Spaceship();
    m_scene->addItem(m_ship);
    m_ship->loadFrames({
        ":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
        ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"
    });
    m_ship->setTargetHeightPx(70);
    m_ship->startIdle(6);
    m_ship->setZValue(70);

    m_pxScraps = {
        QPixmap(":/scrap1.png"),
        QPixmap(":/scrap2.png"),
        QPixmap(":/scrap3.png"),
        QPixmap(":/scrap4.png")
    };
    for (int i = 0; i < 4; ++i) {
        if (i >= m_pxScraps.size() || m_pxScraps[i].isNull()) {
            QPixmap tmp(36,22); tmp.fill(Qt::gray);
            if (i < m_pxScraps.size()) m_pxScraps[i] = tmp; else m_pxScraps.push_back(tmp);
        }
    }

    // Ticker
    connect(&m_tick, &QTimer::timeout, this, &LevelHistoriaScreen::tick);
    m_tick.setInterval(kTickMs);

    setupQuestions();
}

void LevelHistoriaScreen::onEnter(GameView* view)
{
    view->setScene(m_scene);
    if (view && view->viewport()) onResize(view->viewport()->size());
    placeShip();

    setupQuestions();
    m_correct = 0;
    m_inQuestion = false;
    m_gameOver = false;
    m_awardedLife = false;

    m_keys.clear();
    m_tick.start();

    m_showingInstr = true;
    showInstructions();
}

void LevelHistoriaScreen::onResize(const QSize& sz)
{
    if (!m_scene || sz.width()<=0 || sz.height()<=0) return;
    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    if (m_ship) placeShip();
}

void LevelHistoriaScreen::placeShip()
{
    if (!m_ship) return;
    const QRectF R = m_scene->sceneRect();
    m_ship->setPos(R.center().x(), R.bottom()-90);
}

void LevelHistoriaScreen::onKeyPress(int key)
{
    if (m_showingInstr) {
        if (key==Qt::Key_Space || key==Qt::Key_Return || key==Qt::Key_Enter) {
            hideInstructions();
            return;
        }
        if (key == Qt::Key_Escape) { emit requestScreenChange("Level2"); return; }
        return;
    }
    if (key == Qt::Key_Escape) { emit requestScreenChange("Level2"); return; }
    m_keys.insert(key);
}

void LevelHistoriaScreen::onKeyRelease(int key)
{
    if (m_showingInstr) { m_keys.clear(); return; }
    m_keys.remove(key);
}

void LevelHistoriaScreen::tick()
{
    if (!m_ship || m_gameOver) return;
    if (m_showingInstr) return;

    // mover nave
    const QRectF R = m_scene->sceneRect();
    QPointF p = m_ship->pos();
    if (m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left))  { p.rx() -= m_speed; }
    if (m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right)) { p.rx() += m_speed; }
    if (m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up))    p.ry() -= m_speed;
    if (m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down))  p.ry() += m_speed;
    p.setX(qBound(R.left()+30.0, p.x(), R.right()-30.0));
    p.setY(qBound(R.top()+100.0, p.y(), R.bottom()-50.0));
    m_ship->setPos(p);

    if (m_inQuestion && !m_scraps.isEmpty()) {
        for (ScrapItem* s : m_scraps) {
            if (s && m_ship->collidesWithItem(s)) {
                chooseAnswer(s->answerIndex);
                break;
            }
        }
    }
}

void LevelHistoriaScreen::setupQuestions()
{
    m_q.clear();
    const QList<Question> seed = {
        { "Después del feudalismo medieval, surge una nueva clase social:",
         {"La monarquía","El mercantilismo","La burguesía","El proletariado"}, 2 },
        { "El renacimiento ve nacer monarquías europeas centralizadas como:",
         {"Grecia","Inglaterra","Yugoslavia","Egipto"}, 1 },
        { "Antes del estado moderno, Italia dividida en ciudades-estado como:",
         {"Florencia–Nápoles","Ámsterdam–Cracovia","Reims–Colonia","Milán–Lourdes"}, 0 },
        { "La toma de Constantinopla (bloqueo de la ruta de la seda) ocurrió en:",
         {"Eslovaquia","Estambul, Turquía","Mesopotamia","Jerusalén"}, 1 },
        { "Declive feudal + comercio + resurgir clásico + innovaciones como:",
         {"imprenta y brújula","La rueda y la escritura","Máquinas de vapor","La pólvora y la rueda"}, 0 }
    };
    for (const auto& q : seed) m_q.enqueue(q);
    m_total = m_q.size();
}

void LevelHistoriaScreen::showInstructions()
{
    const QRectF R = m_scene->sceneRect();
    const qreal W=640, H=170, x=R.center().x()-W/2, y=R.top()+30;

    if (!m_instrBG) {
        m_instrBG = m_scene->addRect(QRectF(0,0,W,H),
                                     QPen(QColor(255,255,255,230),1),
                                     QBrush(QColor(0,0,0,200)));
        m_instrBG->setZValue(300);
    }
    if (!m_instrTxt) {
        m_instrTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_instrTxt->setZValue(301);
        UiTheme::applyGlow(m_instrTxt);
    }

    const QString html =
        "<div style='font-size:18px;margin-bottom:4px'><b>HISTORIA — Recoge el SCRAP correcto</b></div>"
        "<div>• Mueve la nave con <b>W/A/S/D</b> o flechas.</div>"
        "<div>• Aparecen <b>4 piezas de scrap</b> con respuestas (1–4).</div>"
        "<div>• Toca el scrap que corresponda a la respuesta correcta.</div>"
        "<div>• Ganas solo si aciertas <b>todas</b>.</div>";

    m_instrBG->setRect(0,0,W,H);
    m_instrBG->setPos(x,y);

    m_instrTxt->setHtml(html);
    m_instrTxt->setTextWidth(W-30);
    m_instrTxt->setDefaultTextColor(UiTheme::text());
    m_instrTxt->setPos(x+15,y+10);

    m_instrBG->show();
    m_instrTxt->show();
}

void LevelHistoriaScreen::hideInstructions()
{
    if (m_instrBG)  m_instrBG->hide();
    if (m_instrTxt) m_instrTxt->hide();
    m_showingInstr = false;

    presentQuestion();
    m_inQuestion = true;
}

void LevelHistoriaScreen::presentQuestion()
{
    clearQuestionHUD();

    const QRectF R = m_scene->sceneRect();
    const qreal maxW = qMin<qreal>(R.width()-60, 680);
    const qreal pad = 16;

    if (!m_qBG) {
        m_qBG = m_scene->addRect(QRectF(), QPen(QColor(255,255,255,220),1),
                                 QBrush(QColor(0,0,0,180)));
        m_qBG->setZValue(200);
    }
    if (!m_qTxt) {
        m_qTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_qTxt->setZValue(201);
        UiTheme::applyGlow(m_qTxt);
    }

    if (m_q.isEmpty()) { endGame(m_correct == m_total); return; }

    const auto& q = m_q.head();
    QString html = QString("<div><b>%1</b></div>").arg(q.text);
    m_qTxt->setHtml(html);
    m_qTxt->setDefaultTextColor(UiTheme::text());
    m_qTxt->setTextWidth(maxW - 2*pad);

    const QRectF t = m_qTxt->boundingRect();
    const qreal W = t.width()+2*pad, H = t.height()+2*pad;
    const qreal X = R.center().x() - W/2, Y = R.top() + 20;

    m_qBG->setRect(0,0,W,H);  m_qBG->setPos(X,Y);
    m_qTxt->setPos(X+pad, Y+pad);
    m_qBG->show(); m_qTxt->show();

    spawnScrapsForCurrentQuestion();
}

void LevelHistoriaScreen::spawnScrapsForCurrentQuestion()
{
    clearScraps();
    if (m_q.isEmpty()) return;

    const QRectF R = m_scene->sceneRect();
    const auto& q = m_q.head();

    const QPointF spots[4] = {
                              { R.center().x() - 280, R.center().y() - 40 },
                              { R.center().x() + 280, R.center().y() - 40 },
                              { R.center().x() - 280, R.center().y() + 120 },
                              { R.center().x() + 280, R.center().y() + 120 },
                              };

    for (int i=0;i<4;++i) {
        const QPixmap px = (i < m_pxScraps.size() ? m_pxScraps[i] : QPixmap());
        auto* s = new ScrapItem(px);
        s->answerIndex = i;

        const qreal targetH = 40.0;
        if (s->pixmap().height() > 0) {
            s->setScale(targetH / s->pixmap().height());
        }
        s->setOffset(-s->pixmap().width()/2.0, -s->pixmap().height()/2.0);
        s->setZValue(50);
        s->setTransformationMode(Qt::SmoothTransformation);
        s->setShapeMode(QGraphicsPixmapItem::MaskShape);
        s->setPos(spots[i]);

        m_scene->addItem(s);
        m_scraps << s;

        auto* txt = m_scene->addText(QString("%1) %2").arg(i+1).arg(q.opts.value(i)),
                                     UiTheme::fontMedium(true));
        txt->setDefaultTextColor(UiTheme::text());
        UiTheme::applyGlow(txt);
        txt->setZValue(61);
        txt->setPos(spots[i].x() - txt->boundingRect().width()/2.0,
                    spots[i].y() - 40);
    }
}

void LevelHistoriaScreen::clearScraps()
{
    for (ScrapItem* s : m_scraps) if (s && s->scene()) {
            QList<QGraphicsItem*> near = m_scene->items(QRectF(s->pos()-QPointF(200,80), QSizeF(400,120)));
            for (QGraphicsItem* it : near) {
                if (auto* t = qgraphicsitem_cast<QGraphicsTextItem*>(it)) {
                    if (qFuzzyCompare(t->zValue(), 61.0)) { if (t->scene()) m_scene->removeItem(t); delete t; }
                }
            }
            m_scene->removeItem(s); delete s;
        }
    m_scraps.clear();
}

void LevelHistoriaScreen::clearQuestionHUD()
{
    if (m_qBG)  m_qBG->hide();
    if (m_qTxt) m_qTxt->hide();
}

void LevelHistoriaScreen::chooseAnswer(int optIdx)
{
    if (!m_inQuestion || m_gameOver || m_q.isEmpty()) return;

    const bool ok = (optIdx == m_q.head().correct);
    showFeedback(ok);
    if (ok) ++m_correct;

    m_inQuestion = false;
    clearScraps();

    m_q.dequeue();

    QTimer::singleShot(700, m_scene, [this]{
        clearQuestionHUD();
        if (m_q.isEmpty()) {
            endGame(m_correct == m_total);
        } else {
            presentQuestion();
            m_inQuestion = true;
        }
    });
}

void LevelHistoriaScreen::showFeedback(bool ok)
{
    if (!m_feedback) {
        m_feedback = m_scene->addText("", UiTheme::fontLarge(true));
        m_feedback->setZValue(500);
        UiTheme::applyGlow(m_feedback);
    }
    m_feedback->setDefaultTextColor(ok ? UiTheme::accent() : QColor("#FF6347"));
    m_feedback->setPlainText(ok ? "¡Correcta!" : "Incorrecta");

    const QRectF R = m_scene->sceneRect();
    m_feedback->setPos(R.center().x() - m_feedback->boundingRect().width()/2.0,
                       R.top() + 70);
    m_feedback->show();

    QTimer::singleShot(kFeedbackMs, m_scene, [this]{
        if (!m_gameOver && m_feedback) m_feedback->hide();
    });
}

void LevelHistoriaScreen::endGame(bool won)
{
    m_gameOver = true;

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
    const qreal W=520,H=180,bx=R.center().x()-W/2,by=R.center().y()-H/2;

    m_resultBG->setRect(0,0,W,H);
    m_resultBG->setPos(bx,by);
    m_resultBG->show();

    const QString sub = QString("%1 / %2 correctas").arg(m_correct).arg(m_total);
    m_resultTxt->setDefaultTextColor(won ? UiTheme::accent() : QColor("#FF6347"));
    m_resultTxt->setPlainText(QString("%1\n%2").arg(won ? "¡GANASTE!" : "PERDISTE").arg(sub));
    m_resultTxt->setPos(bx + (W - m_resultTxt->boundingRect().width())/2.0, by+24);
    m_resultTxt->show();

    if (won && !m_awardedLife) { emit requestAddLife(+1); m_awardedLife = true; }

    emit quizFinished(m_correct);

    QTimer::singleShot(2500, m_scene, [this]{ emit requestScreenChange("Level2"); });
}
