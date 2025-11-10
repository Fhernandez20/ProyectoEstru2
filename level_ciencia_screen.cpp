#include "level_ciencia_screen.h"
#include "gameview.h"

#include <QRandomGenerator>
#include <QtMath>

// Ajustes
static constexpr int    kFeedbackMs   = 2200;
static constexpr qreal  kInvaderBaseSpeed = 0.6;
static constexpr qreal  kPushBackPx   = 120.0;
static constexpr qreal  kDashPx       = 90.0;
static constexpr int    kSpeedBoostMs = 2000;

LevelCienciaScreen::LevelCienciaScreen(QObject* parent)
    : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/Dusty Moon.png"));
    m_scene->addItem(m_bg);

    m_robot = new Robot();
    m_robot->addDeathAnimation(":/damaged and death.png", 8);
    m_robot->setZValue(70);
    m_robot->setTargetVisualPx(96);
    m_robot->setFPS(8);
    m_robot->initDefaultAnimations(6,3,6);
    m_scene->addItem(m_robot);

    m_invader = new Invader(this);
    m_invader->addRunFromStrip(":/Run.png", 6);
    m_invader->addAttackFromStrip(":/attack 2.png", 7);
    m_invader->setFPS(8);
    m_invader->setScale(3.5);

    m_invader->resetTransform();
    m_invader->setTransformOriginPoint(0, 0);
    m_invader->setTransform(QTransform::fromScale(-1, 1),true);

    m_invader->setBaseSpeed(0.0);
    m_scene->addItem(m_invader);

    connect(m_invader, &Invader::reachedTarget, this, [this]{
        if (m_gameOver) return;
        m_gameOver = true;

        m_inQuestion = false;
        clearQuestionHUD();

        m_invader->setBaseSpeed(0.0);
        m_invader->setState(Invader::State::Attack, true);

        connect(m_invader, &Invader::attackFinished, this, [this]{
            connect(m_robot, &Robot::deathFinished, this, [this]{
                endGame(false);
            }, Qt::SingleShotConnection);
            m_robot->playDeath(false);
        }, Qt::SingleShotConnection);
    });

    setupQuestions();
}

LevelCienciaScreen::~LevelCienciaScreen()
{
    if (m_invader) m_invader->detachExternalTicker();
    if (m_robot)   m_robot->detachExternalTicker();
}

void LevelCienciaScreen::onEnter(GameView* view)
{
    view->setScene(m_scene);
    if (view && view->viewport()) onResize(view->viewport()->size());

    m_robot->attachToExternalTicker(m_scene->ticker());
    m_invader->attachToExternalTicker(m_scene->ticker());

    m_robot->setState(Robot::State::Idle, true);

    m_queue.clear();
    m_hasCurrent = false;
    m_totalQuestions = 0;
    m_correctThisRun = 0;
    m_inQuestion = false;
    m_gameOver = false;
    m_awardedLife = false;

    setupQuestions();

    m_showingInstructions = true;
    showInstructions();
}

void LevelCienciaScreen::onExit()
{
    if (m_invader) m_invader->detachExternalTicker();
    if (m_robot)   m_robot->detachExternalTicker();
}

void LevelCienciaScreen::onResize(const QSize& sz)
{
    if (!m_scene || sz.width()<=0 || sz.height()<=0) return;
    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());

    placeRobot();
    placeInvader();
}

void LevelCienciaScreen::placeRobot()
{
    const QRectF R = m_scene->sceneRect();
    const qreal y = R.bottom() - 190;
    const qreal x = R.left() + 120;
    m_robot->setPos(x, y);
}

void LevelCienciaScreen::placeInvader()
{
    const QRectF R = m_scene->sceneRect();
    const qreal startX  = R.right() - 120;
    const qreal targetX = m_robot->x() + 40;
    m_invader->setPos(startX, m_robot->y()+60);
    m_invader->setTargetX(targetX);
}

void LevelCienciaScreen::showInstructions()
{
    const QRectF R = m_scene->sceneRect();
    const qreal W = 620, H = 170, x = R.center().x()-W/2, y = R.center().y()-H*0.7;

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
        "<div style='font-size:18px;margin-bottom:4px'><b>CIENCIA — Instrucciones</b></div>"
        "<div>• El <b>Invader</b> se acerca desde un borde.</div>"
        "<div>• Responde con <b>1–4</b> lo más rápido posible.</div>"
        "<div>• Si toca al robot, <span style='color:#FF6347'><b>pierdes</b></span>.</div>";

    m_instrBG->setRect(0,0,W,H);
    m_instrBG->setPos(x,y);

    m_instrTxt->setHtml(html);
    m_instrTxt->setTextWidth(W-30);
    m_instrTxt->setDefaultTextColor(UiTheme::text());
    m_instrTxt->setPos(x+15,y+10);

    m_instrBG->show();
    m_instrTxt->show();
}

void LevelCienciaScreen::hideInstructions()
{
    if (m_instrBG)  m_instrBG->hide();
    if (m_instrTxt) m_instrTxt->hide();
    m_showingInstructions = false;

    askQuestion();
    m_inQuestion = true;

    if (m_invader) {
        m_invader->setBaseSpeed(kInvaderBaseSpeed);
        m_invader->setState(Invader::State::Run, true);
    }
}

void LevelCienciaScreen::onKeyPress(int key)
{
    if (m_showingInstructions) {
        if (key==Qt::Key_Return || key==Qt::Key_Enter || key==Qt::Key_Space ||
            key==Qt::Key_1 || key==Qt::Key_2 || key==Qt::Key_3 || key==Qt::Key_4) {
            hideInstructions();
            return;
        }
    }

    if (key == Qt::Key_Escape) { emit requestScreenChange("Level2"); return; }
    if (!m_inQuestion) return;

    int opt = -1;
    if (key == Qt::Key_1 ) opt = 0;
    if (key == Qt::Key_2 ) opt = 1;
    if (key == Qt::Key_3 ) opt = 2;
    if (key == Qt::Key_4 ) opt = 3;

    if (opt != -1) handleAnswer(opt);
}

void LevelCienciaScreen::setupQuestions()
{
    m_queue.clear();

    m_queue.enqueue({ "Entre los siguientes renacentistas, seleccione uno de los precursores filósofo-científico del heliocentrismo:",
                     {"Tomás Moro","Galileo","Platón","Arquímedes"}, 1 });

    m_queue.enqueue({ "El método científico se introduce por el interés de tres filósofos. Uno NO es precursor del método científico:",
                     {"Francis Bacon","Galileo Galilei","Nicolás Maquiavelo","René Descartes"}, 2 });

    m_queue.enqueue({ "Es uno de los precursores del pensamiento Moderno:",
                     {"Isaac Newton","René Descartes","Erasmo de Róterdam","Francis Bacon"}, 1 });

    m_queue.enqueue({ "De los siguientes filósofos, niega el geocentrismo:",
                     {"Aristóteles","Nicolás Copérnico","Tomás de Aquino","Isaac Newton"}, 1 });

    m_queue.enqueue({ "Uno de los inventos que suscitó un conocimiento ilimitado, fue el de Gutenberg:",
                     {"El astrolabio","La imprenta","La Nao y la Carabela","El Telescopio"}, 1 });

    m_totalQuestions = m_queue.size();
}

void LevelCienciaScreen::askQuestion()
{
    if (m_queue.isEmpty()) {
        endGame(m_correctThisRun == m_totalQuestions && m_totalQuestions>0);
        return;
    }

    m_current = m_queue.dequeue();
    m_hasCurrent = true;

    const QRectF R = m_scene->sceneRect();
    const qreal maxW = qMin<qreal>(R.width()-60, 640);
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

    const auto& q = m_current;
    QString html = QString(
                       "<div><b>%1</b></div><br/>"
                       "<div>1) %2</div>"
                       "<div>2) %3</div>"
                       "<div>3) %4</div>"
                       "<div>4) %5</div>"
                       ).arg(q.text).arg(q.options[0]).arg(q.options[1]).arg(q.options[2]).arg(q.options[3]);

    m_qTxt->setHtml(html);
    m_qTxt->setDefaultTextColor(UiTheme::text());
    m_qTxt->setTextWidth(maxW - 2*pad);

    const QRectF t = m_qTxt->boundingRect();
    const qreal W = t.width()+2*pad;
    const qreal H = t.height()+2*pad;
    const qreal X = R.center().x() - W/2;
    const qreal Y = R.top() + 40;

    m_qBG->setRect(0,0,W,H);
    m_qBG->setPos(X,Y);
    m_qTxt->setPos(X+pad,Y+pad);

    m_qBG->show();
    m_qTxt->show();
}

void LevelCienciaScreen::clearQuestionHUD()
{
    if (m_qBG)  m_qBG->hide();
    if (m_qTxt) m_qTxt->hide();
}

void LevelCienciaScreen::handleAnswer(int optIdx)
{
    if (!m_inQuestion || m_gameOver || !m_hasCurrent) return;

    // Bloquear inmediatamente
    m_inQuestion = false;

    // Blindaje del índice
    if (optIdx < 0) optIdx = 0;
    if (optIdx > 3) optIdx = 3;

    const bool correct = (optIdx == m_current.correct);

    qDebug() << "[Ciencia] opt=" << optIdx
             << "correct=" << m_current.correct
             << (correct ? "OK" : "FAIL");

    if (correct) ++m_correctThisRun;

    showFeedback(correct);

    m_hasCurrent = false;

    QTimer::singleShot(700, m_scene, [this]{
        clearQuestionHUD();
        if (m_queue.isEmpty()) {
            endGame(m_correctThisRun == m_totalQuestions && m_totalQuestions>0);
        } else {
            askQuestion();
            m_inQuestion = true;
        }
    });
}

void LevelCienciaScreen::showFeedback(bool correct)
{
    if (!m_feedbackTxt) {
        m_feedbackTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_feedbackTxt->setZValue(500);
        UiTheme::applyGlow(m_feedbackTxt);
    }
    m_feedbackTxt->setDefaultTextColor(correct ? UiTheme::accent() : QColor("#FF6347"));
    m_feedbackTxt->setPlainText(correct ? "¡Correcta!" : "Incorrecta");

    const QRectF R = m_scene->sceneRect();
    m_feedbackTxt->setPos(R.center().x() - m_feedbackTxt->boundingRect().width()/2.0,
                          R.top() + 12);
    m_feedbackTxt->show();

    QTimer::singleShot(kFeedbackMs, m_scene, [this]{
        if (!m_gameOver && m_feedbackTxt) m_feedbackTxt->hide();
    });
}

void LevelCienciaScreen::endGame(bool won)
{
    if (m_gameOver && !won) {
    } else {
        m_gameOver = true;
    }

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
    const qreal W=520, H=180, bx=R.center().x()-W/2, by=R.center().y()-H/2;

    m_resultBG->setRect(0,0,W,H);
    m_resultBG->setPos(bx,by);
    m_resultBG->show();

    m_resultTxt->setDefaultTextColor(won ? UiTheme::accent() : QColor("#FF6347"));
    const QString sub = QString("%1 / %2 correctas")
                            .arg(m_correctThisRun).arg(m_totalQuestions);
    m_resultTxt->setPlainText(QString("%1\n%2")
                                  .arg(won ? "¡GANASTE!" : "PERDISTE")
                                  .arg(sub));
    m_resultTxt->setPos(bx + (W - m_resultTxt->boundingRect().width())/2.0,
                        by + 24);
    m_resultTxt->show();

    if (won && !m_awardedLife) {
        emit requestAddLife(+1);
        m_awardedLife = true;
    }

    emit quizFinished(m_correctThisRun);
    QTimer::singleShot(2500, m_scene, [this]{
        emit requestScreenChange("Level2");
    });
}
