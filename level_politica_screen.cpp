#include "level_politica_screen.h"
#include "gameview.h"

#include <QGraphicsView>
#include <QRandomGenerator>
#include <QPainter>
#include <QImage>
#include <QtMath>

// ======= Tuning =======
static constexpr int    kTickMs        = 16;
static constexpr int    kSpawnMs       = 350;
static constexpr double kRobotSpeed    = 5.0;
static constexpr double kLeftMargin    = 20.0;
static constexpr double kRightMargin   = 20.0;
static constexpr double kGroundLift    = 50;
static constexpr double kMeteorScale   = 2.0;
static constexpr int    kWaveMin       = 1;
static constexpr int    kWaveMax       = 3;
static constexpr int    kFeedbackMs    = 2200;

LevelPoliticaScreen::LevelPoliticaScreen(QObject* parent)
    : Screen(parent)
{
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    m_bg = new Background(QPixmap(":/Hidden Desert.png"));
    m_scene->addItem(m_bg);

    m_pxMeteor = QPixmap(":/flaming_meteor.png");
    if (m_pxMeteor.isNull()) {
        QImage img(32,32,QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter p(&img);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255,140,0));
        p.drawEllipse(0,0,32,32);
        p.end();
        m_pxMeteor = QPixmap::fromImage(img);
    }

    m_robot = new Robot();
    m_scene->addItem(m_robot);
    m_robot->setZValue(50);
    m_robot->setTargetVisualPx(96);
    m_robot->setFPS(8);
    m_robot->initDefaultAnimations(6, 3, 6);
    m_robot->addDeathAnimation(":/damaged and death.png", 8);

    connect(&m_timer, &QTimer::timeout, this, &LevelPoliticaScreen::tick);
    m_timer.setInterval(kTickMs);

    connect(&m_spawn, &QTimer::timeout, this, &LevelPoliticaScreen::spawnMeteor);
    m_spawn.setInterval(kSpawnMs);

    setupQuestions();
}

LevelPoliticaScreen::~LevelPoliticaScreen() {
    for (auto* m : m_meteors) if (m && m->scene()) delete m;
    m_meteors.clear();
}

void LevelPoliticaScreen::onEnter(GameView* view)
{
    view->setScene(m_scene);
    if (view && view->viewport()) onResize(view->viewport()->size());

    m_robot->attachToExternalTicker(m_scene->ticker());
    m_robot->setState(Robot::State::Idle, true);

    m_score  = 0;
    m_correctThisRun = 0;
    m_awardedLife = false;
    m_inQuestion  = false;
    m_gameOver = false;
    m_won      = false;

    clearAllMeteors();

    m_queue.clear();
    setupQuestions();
    m_current = Question{};
    m_inQuestion = false;

    m_timer.start();
    m_spawn.stop();

    m_showingInstructions = true;
    showInstructions();
}

void LevelPoliticaScreen::onExit()
{
    m_timer.stop();
    m_spawn.stop();
    m_robot->detachExternalTicker();
}

void LevelPoliticaScreen::onResize(const QSize& sz)
{
    if (!m_scene || sz.width()<=0 || sz.height()<=0) return;
    m_scene->setSceneRect(0,0,sz.width(), sz.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    placeRobotOnGround();
}

void LevelPoliticaScreen::placeRobotOnGround()
{
    if (!m_robot) return;
    const QRectF R = m_scene->sceneRect();
    const double groundY = R.bottom() - kGroundLift;
    if (m_robot->pos().isNull())
        m_robot->setPos(R.center().x(), groundY);
    else
        m_robot->setY(groundY);
}

void LevelPoliticaScreen::onKeyPress(int key)
{
    m_keys.insert(key);
    if (m_showingInstructions) {
        const bool isMoveKey = (key==Qt::Key_A || key==Qt::Key_Left ||
                                key==Qt::Key_D || key==Qt::Key_Right);
        if (key == Qt::Key_Return || key == Qt::Key_Enter || isMoveKey) {
            hideInstructions();
            startQuestionPhase();
            return;
        }
    }
    if (m_robot) m_robot->noteUserActivity();

    if (key == Qt::Key_Escape) { emit requestScreenChange("Level2"); return; }

    if (m_robot && (key==Qt::Key_A || key==Qt::Key_Left))  m_robot->setFacing(Robot::Facing::Left);
    if (m_robot && (key==Qt::Key_D || key==Qt::Key_Right)) m_robot->setFacing(Robot::Facing::Right);

    if (m_inQuestion && key >= Qt::Key_1 && key <= Qt::Key_4) {
        handleAnswer(key - Qt::Key_1);
        return;
    }
}

void LevelPoliticaScreen::onKeyRelease(int key)
{
    m_keys.remove(key);
    if (m_robot) m_robot->noteUserActivity();

    bool any = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left) ||
               m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);
    if (!any && !m_inQuestion && m_robot) {
        m_robot->setState(Robot::State::Idle, false);
    }
}

void LevelPoliticaScreen::tick()
{
    if (m_gameOver) return;

    const QRectF R = m_scene->sceneRect();

    if (m_robot) {
        const bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
        const bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);

        if (left && !right)  m_robot->setFacing(Robot::Facing::Left);
        if (right && !left)  m_robot->setFacing(Robot::Facing::Right);

        QPointF p = m_robot->pos();
        if (left)  p.rx() -= kRobotSpeed;
        if (right) p.rx() += kRobotSpeed;
        p.setX(qBound(R.left()+kLeftMargin, p.x(), R.right()-kRightMargin));
        m_robot->setPos(p);
    }

    QVector<Meteor*> toDelete;
    bool clearAll = false;

    for (Meteor* m : m_meteors) {
        if (!m) continue;
        m->moveBy(m->vx, m->vy);
        if (m->y() > R.bottom()+60.0) { toDelete << m; continue; }

        if (m_robot && m_inQuestion && m->collidesWithItem(m_robot)) {
            clearAll = true;
            m_spawn.stop();
            m_inQuestion = false;

            connect(m_robot, &Robot::deathFinished, this, [this]{
                endGame(false);
            }, Qt::SingleShotConnection);

            m_robot->playDeath(false);
            break;
        }
    }

    if (clearAll) {
        clearAllMeteors();
    } else {
        for (Meteor* m : toDelete) {
            m_meteors.removeOne(m);
            if (m && m->scene()) delete m;
        }
    }
}

void LevelPoliticaScreen::spawnMeteor()
{
    if (m_showingInstructions || m_gameOver) return;

    const QRectF R = m_scene->sceneRect();

    int count = kWaveMin + int(std::floor(QRandomGenerator::global()->generateDouble() * (kWaveMax - kWaveMin + 1)));
    for (int i = 0; i < count; ++i) {
        // tamaño grande
        const int w = int(std::round(m_pxMeteor.width()  * kMeteorScale));
        const int h = int(std::round(m_pxMeteor.height() * kMeteorScale));
        QPixmap big = m_pxMeteor.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);

        auto* m = new Meteor(big);

        const double minX = R.left()  + 60.0;
        const double maxX = R.right() - 60.0;
        const double x    = QRandomGenerator::global()->generateDouble() * (maxX - minX) + minX;
        const double y    = R.top() - 40.0;

        m->setPos(x, y);

        m->vx = (QRandomGenerator::global()->generateDouble() - 0.5) * 1.3;
        m->vy = 2.8 + QRandomGenerator::global()->generateDouble() * 1.6;

        m_scene->addItem(m);
        m_meteors << m;
    }
}

void LevelPoliticaScreen::setupQuestions()
{
    QQueue<Question> q;
    q.enqueue({ "Durante el renacimiento, el modelo de gobierno es uno de los siguientes:",
               {"Monarquía absoluta","Tiranía republicana","Democracia participativa","Liberalismo político"}, 0 });
    q.enqueue({ "De los siguientes acontecimientos, seleccione el que inicia el período moderno:",
               {"Toma de Constantinopla","Tratado de Paz de Westfalia","Toma de la Bastilla","La ruta de la seda"}, 1 });
    q.enqueue({ "Durante el siglo XV, la sociedad se estratifica en tres estamentos definidos:",
               {"Clase media, baja y alta","Nobleza, clero y estado llano","Artesanos, guardianes y gobernantes","Burgueses, siervos y clérigos"}, 1 });
    q.enqueue({ "Aparece el realismo político, basado en un orden establecido y recomendaciones de cómo gobernar. ¿Quién lo representa?",
               {"Tomás Moro","Jean Bodin","Nicolás Maquiavelo","Erasmo de Rotterdam"}, 2 });
    q.enqueue({ "Terminada la Edad Media, en el contexto de la política resulta que:",
               {"La Iglesia resalta su poder","La Iglesia pierde el papel rector en la política","La Iglesia evangélica se posiciona en la política","La política desaparece"}, 1 });

    m_queue = q;
    m_totalQuestions = m_queue.size();
}

void LevelPoliticaScreen::askQuestion()
{
    if (m_queue.isEmpty()) {
        const bool allCorrect = (m_correctThisRun == m_totalQuestions && m_totalQuestions>0);
        endGame(allCorrect);
        return;
    }

    m_current = m_queue.head();
    if (m_robot) m_robot->setState(Robot::State::Idle, true);

    const QRectF R = m_scene->sceneRect();

    if (!m_qBG) {
        m_qBG = m_scene->addRect(QRectF(), QPen(QColor(255,255,255,220),1),
                                 QBrush(QColor(0,0,0,180)));
        m_qBG->setZValue(200);
    }
    if (!m_qTxt) {
        m_qTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_qTxt->setDefaultTextColor(UiTheme::text());
        m_qTxt->setZValue(201);
        UiTheme::applyGlow(m_qTxt);
    }

    QString html = QString(
                       "<div><b>%1</b></div><br/>"
                       "<div>1) %2</div>"
                       "<div>2) %3</div>"
                       "<div>3) %4</div>"
                       "<div>4) %5</div>"
                       ).arg(m_current.text)
                       .arg(m_current.options.value(0))
                       .arg(m_current.options.value(1))
                       .arg(m_current.options.value(2))
                       .arg(m_current.options.value(3));

    const qreal maxW   = qMin<qreal>(R.width() - 60.0, 620.0);
    const qreal pad    = 16.0;

    m_qTxt->setHtml(html);
    m_qTxt->setFont(UiTheme::fontLarge(true));
    m_qTxt->setDefaultTextColor(UiTheme::text());
    m_qTxt->setTextWidth(maxW - 2*pad);
    QRectF tbr = m_qTxt->boundingRect();

    const qreal boxW = tbr.width()  + 2*pad;
    const qreal boxH = tbr.height() + 2*pad;

    const qreal boxX = R.center().x() - boxW/2.0;
    const qreal boxY = R.center().y() - boxH/2.0;

    m_qBG->setRect(QRectF(0,0,boxW,boxH));
    m_qBG->setPos(boxX, boxY);

    m_qTxt->setPos(boxX + pad, boxY + pad);

    m_qBG->setVisible(true);
    m_qTxt->setVisible(true);
}

void LevelPoliticaScreen::clearQuestionHUD()
{
    if (m_qBG)  m_qBG->setVisible(false);
    if (m_qTxt) m_qTxt->setVisible(false);
}

void LevelPoliticaScreen::handleAnswer(int optIdx)
{
    if (!m_inQuestion || m_gameOver || m_queue.isEmpty()) return;

    const bool correct = (optIdx == m_current.correct);

    showFeedback(correct);
    if (correct) {
        m_score += 10;
        m_correctThisRun++;
    }

    m_queue.dequeue();

    m_inQuestion = false;

    clearAllMeteors();

    QTimer::singleShot(600, m_scene, [this]() {
        clearQuestionHUD();
        askQuestion();
        m_inQuestion = (!m_queue.isEmpty() && !m_gameOver);
    });
}

void LevelPoliticaScreen::endGame(bool won)
{
    if (m_gameOver) return;
    m_gameOver = true;
    m_won      = won;

    m_spawn.stop();

    if (m_feedbackTxt) m_feedbackTxt->hide();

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

    const QString sub = QString("%1 / %2 correctas")
                            .arg(m_correctThisRun)
                            .arg(m_totalQuestions);

    m_resultTxt->setDefaultTextColor(won ? UiTheme::accent() : QColor("#FF6347"));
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

void LevelPoliticaScreen::showInstructions()
{
    const QRectF R = m_scene->sceneRect();

    const qreal boxW = 520;
    const qreal boxH = 170;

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
        "<div style='font-size:18px;margin-bottom:4px'><b>POLÍTICA — Instrucciones</b></div>"
        "<div>• Mueve el robot con <b>A/D</b>.</div>"
        "<div>• Responde con <b>1–4</b>.</div>"
        "<div>• Si un meteorito choca al robot → <span style='color:#FF6347'><b>PIERDES!!</b></span>.</div>";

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

void LevelPoliticaScreen::hideInstructions()
{
    if (m_instrBG)  m_instrBG->setVisible(false);
    if (m_instrTxt) m_instrTxt->setVisible(false);
    m_showingInstructions = false;
}

void LevelPoliticaScreen::startQuestionPhase()
{
    askQuestion();
    m_inQuestion = (!m_queue.isEmpty());
    m_spawn.start();
}

void LevelPoliticaScreen::showFeedback(bool correct)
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
    m_feedbackTxt->setPos(
        R.center().x() - m_feedbackTxt->boundingRect().width()/2.0,
        R.top() + 60
        );
    m_feedbackTxt->show();

    QTimer::singleShot(kFeedbackMs, m_scene, [this]{
        if (!m_gameOver && m_feedbackTxt) m_feedbackTxt->hide();
    });
}

void LevelPoliticaScreen::clearAllMeteors()
{
    for (Meteor* k : m_meteors) {
        if (k && k->scene()) delete k;
    }
    m_meteors.clear();
}
