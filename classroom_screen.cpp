#include "classroom_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "kant.h"
#include "robot.h"
#include "game_theme.h"
#include "descartesnpc.h"


#include <QtMath>
#include <algorithm>
#include <cmath>


// === POSICIONES MANUALES DE HOTSPOTS (EDITA A TU GUSTO) ===
static QPointF kPos_BookEthics      = QPointF(80, 450);
static qreal   kRad_BookEthics      = 30;

static QPointF kPos_BookKnowledge   = QPointF(140, 450);
static qreal   kRad_BookKnowledge   = 30;

static QPointF kPos_SolarSystem     = QPointF(400, 540);
static qreal   kRad_SolarSystem     = 30;

static QPointF kPos_Board           = QPointF(400,450);
static qreal   kRad_Board           = 30;

static QPointF kPos_Plants          = QPointF(600, 540);
static qreal   kRad_Plants          = 30;

static QPointF kPos_Kant            = QPointF(700, 460);
static qreal   kRad_Kant            = 30;

static qreal   kLabelGap            = 18.0;

namespace {
// Distancia para “cerca de hotspot”
constexpr double kInteractDist = 60.0;
// === POSICIONES MANUALES DE HOTSPOTS (EDITA A TU GUSTO) ===

// Estética temporal de marcadores
QPen   spotPen()   { QPen p; p.setWidthF(2.0); return p; }
QBrush spotBrush() { QBrush b(Qt::NoBrush); return b; }

// Caja de diálogo
QRectF dialogRectFor(const QRectF& sceneRect) {
    const double w = std::min(820.0, sceneRect.width() - 80.0);
    const double h = 220.0;
    const double x = sceneRect.center().x() - w/2.0;
    const double y = sceneRect.top() + 40.0;
    return {x,y,w,h};
}
}

ClassroomScreen::ClassroomScreen(QObject* parent) : Screen(parent) {
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    connect(&m_inputTimer, &QTimer::timeout, this, &ClassroomScreen::handleContinuousInput);
    m_inputTimer.setInterval(16);
}

void ClassroomScreen::onEnter(GameView* view) {
    static bool s_themeInited = false;

    if (!s_themeInited) { UiTheme::init(); s_themeInited = true; }

    if (view) view->setScene(m_scene);
    m_bg = new Background(QPixmap(":/classroom.png"));
    m_scene->addItem(m_bg);
    m_bg->fitToRect(m_scene->sceneRect());

    buildWorld();
    layoutWorld();

    buildHotspots();
    buildKant();


    if (m_player) m_player->attachToExternalTicker(m_scene->ticker());

    if (view && view->viewport()) onResize(view->viewport()->size());

    m_inputTimer.start();

    if (!m_introShown) {
        showPanel(
            "Kant: Hola, viajero del conocimiento.\n\n"
            "Antes de hablar conmigo, observa todas las pistas del aula. "
            "Cada una te dará una clave para comprender mi pensamiento.\n\n"
            "Cuando estés listo, vuelve a mí.",
            "Pulsa E para continuar"
            );
        m_introShown = true;
    }
}

void ClassroomScreen::onExit() {
    m_inputTimer.stop();
    hidePanel();
    hideHint();
    if (m_scene) m_scene->hideHintText();
    if (m_player) m_player->detachExternalTicker();
}

void ClassroomScreen::onResize(const QSize& s) {
    if (!m_scene || s.width()<=0 || s.height()<=0) return;
    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    layoutWorld();

    if (m_dialogPanel) {
        auto r = dialogRectFor(m_scene->sceneRect());
        m_dialogPanel->setRect(r);
        if (m_dialogText)   { m_dialogText->setPos(r.adjusted(16,12,-16,-12).topLeft()); m_dialogText->setTextWidth(r.width()-32); }
        if (m_dialogFooter) { m_dialogFooter->setPos(r.left()+16, r.bottom()-28); }
    }
    updateExitHint();

}

void ClassroomScreen::buildWorld() {
    m_player = new Robot();
    m_scene->addItem(m_player);
    m_player->setZValue(5);
    m_player->setTargetVisualPx(96);

    m_player->setFPS(6);
    m_player->initDefaultAnimations(6,3,6);
    m_player->setState(Robot::State::Idle, true);
    m_player->setFacing(Robot::Facing::Right);
}

void ClassroomScreen::layoutWorld() {
    const QRectF r = m_scene->sceneRect();

    // --- Robot / piso ---
    constexpr double kLeftMargin   = 70.0;
    constexpr double kGroundMargin = 2.0;
    constexpr double kRobotLift    = 82.0;

    if (m_player && !m_player->pixmap().isNull()) {
        const double w = m_player->pixmap().width()  * std::abs(m_player->scale());
        const double h = m_player->pixmap().height() * std::abs(m_player->scale());

        const double x = r.left() + kLeftMargin + w/2.0;
        const double yFloor  = r.bottom() - kGroundMargin - h/2.0;
        const double ySpawn  = yFloor - kRobotLift;

        m_player->setPos(x, ySpawn);

        m_bandTopY    = yFloor - 140.0;
        m_bandBottomY = yFloor + 8.0;
    }

    if (!m_spots.isEmpty()) {
        for (auto& s : m_spots) {
            // Asigna pos y radio según el tipo
            switch (s.type) {
            case SpotType::BookEthics:
                s.pos    = kPos_BookEthics;
                s.radius = kRad_BookEthics;
                break;
            case SpotType::BookKnowledge:
                s.pos    = kPos_BookKnowledge;
                s.radius = kRad_BookKnowledge;
                break;
            case SpotType::SolarSystem:
                s.pos    = kPos_SolarSystem;
                s.radius = kRad_SolarSystem;
                break;
            case SpotType::Board:
                s.pos    = kPos_Board;
                s.radius = kRad_Board;
                break;
            case SpotType::Plants:
                s.pos    = kPos_Plants;
                s.radius = kRad_Plants;
                break;
            case SpotType::KantNPC:
                s.pos    = kPos_Kant;
                s.radius = kRad_Kant;
                break;
            }


            if (s.sprite) {
                s.sprite->setPos(
                    s.pos.x() - s.sprite->boundingRect().width() * s.sprite->scale() / 2,
                    s.pos.y() - s.sprite->boundingRect().height() * s.sprite->scale() / 2
                    );
            }
        }
    }
    const double doorX = r.left() + 80.0;
    const double doorY = (m_player ? m_player->pos().y() : r.center().y());
    m_exitSpot = QPointF(doorX, doorY);
}

void ClassroomScreen::onKeyPress(int key) {
    m_keys.insert(key);
    if (m_player) m_player->noteUserActivity();

    if (m_player) {
        const bool movingKey = (key==Qt::Key_A || key==Qt::Key_D ||
                                key==Qt::Key_Left || key==Qt::Key_Right ||
                                key==Qt::Key_W || key==Qt::Key_S ||
                                key==Qt::Key_Up || key==Qt::Key_Down);
        if (movingKey && !m_wasMoving && !m_quizActive) {
            m_player->setState(Robot::State::Run, true);
            m_wasMoving = true;
        }
    }

    if (key == Qt::Key_Escape) {
        if (!m_quizActive) {
            emit requestScreenChange("HallwayScreen");
        }
        return;
    }

    if (key == Qt::Key_E) {
        if (m_quizActive && m_waitingNextQuestion) {
            m_waitingNextQuestion = false;
            showNextQuestion();
            return;
        }

        if (!m_quizActive && panelVisible()) {
            hidePanel();
            return;
        }

        const int idx = spotNear(m_player ? m_player->pos() : QPointF());
        if (idx >= 0) {
            interactWith(idx);
            return;
        }
    }

    if (m_quizActive && !m_waitingNextQuestion) {
        if (key == Qt::Key_1 || key == Qt::Key_A) { submitAnswer(0); return; }
        if (key == Qt::Key_2 || key == Qt::Key_B) { submitAnswer(1); return; }
        if (key == Qt::Key_3 || key == Qt::Key_C) { submitAnswer(2); return; }
        if (key == Qt::Key_4 || key == Qt::Key_D) { submitAnswer(3); return; }
    }

    if (key == Qt::Key_E && m_nearExit) {
        if (m_quizDone) {
            if (m_scene) m_scene->hideHintText();
            emit requestScreenChange("HallwayScreen");
        }
        return;
    }

}


void ClassroomScreen::onKeyRelease(int key) {
    m_keys.remove(key);

    if (m_player && !m_quizActive) {
        const bool any = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left) ||
                         m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right) ||
                         m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_S) ||
                         m_keys.contains(Qt::Key_Up) || m_keys.contains(Qt::Key_Down);
        if (!any && m_wasMoving) {
            m_player->setState(Robot::State::Idle, true);
            m_wasMoving = false;
        }
    }
}

void ClassroomScreen::handleContinuousInput() {
    if (!m_player || !m_scene) return;

    if (!m_quizActive) {
        const bool left  = m_keys.contains(Qt::Key_A) || m_keys.contains(Qt::Key_Left);
        const bool right = m_keys.contains(Qt::Key_D) || m_keys.contains(Qt::Key_Right);
        const bool up    = m_keys.contains(Qt::Key_W) || m_keys.contains(Qt::Key_Up);
        const bool down  = m_keys.contains(Qt::Key_S) || m_keys.contains(Qt::Key_Down);

        bool moving = false;
        const double speed  = 2.6;
        const QRectF  r     = m_scene->sceneRect();
        const double margin = 40.0;

        QPointF pos    = m_player->pos();
        QPointF target = pos;

        if (left)  { m_player->setFacing(Robot::Facing::Left);
            target.setX(std::max(r.left() + margin, pos.x() - speed)); moving = true; }
        if (right) { m_player->setFacing(Robot::Facing::Right);
            target.setX(std::min(r.right() - margin, pos.x() + speed)); moving = true; }
        if (up)    { target.setY(pos.y() - speed); moving = true; }
        if (down)  { target.setY(pos.y() + speed); moving = true; }

        if (!std::isnan(m_bandTopY) && !std::isnan(m_bandBottomY)) {
            target.setY(std::clamp(target.y(), m_bandTopY, m_bandBottomY));
        }

        if (target != pos) m_player->setPos(target);

        if (moving != m_wasMoving) {
            m_player->setState(moving ? Robot::State::Run : Robot::State::Idle, true);
            m_wasMoving = moving;
        }
    }
    updateExitHint();

    updatePressEHint(m_player->pos());
}

// ===================== Hotspots ======================
void ClassroomScreen::buildHotspots() {
    m_spots.clear();
    const QRectF r = m_scene->sceneRect();

    auto make = [&](SpotType t, const QString& label, const QString& hint)->Hotspot{
        Hotspot s;
        s.seen = false;
        s.type = t;
        s.pos = r.center();
        s.radius = 36.0;
        QPixmap px;

        switch (t) {
        case SpotType::BookEthics:
            px = QPixmap(":/libro1.png");
            break;

        case SpotType::BookKnowledge:
            px = QPixmap(":/libro2.png");
            break;

        case SpotType::SolarSystem:
            px = QPixmap(":/solarsystem.png");
            break;

        case SpotType::Board:
            break;

        case SpotType::Plants:
            px = QPixmap(":/planta.png");
            break;

        }

        s.sprite = new QGraphicsPixmapItem(px);
        s.sprite->setZValue(2);
        s.sprite->setScale(0.7);
        m_scene->addItem(s.sprite);


        s.hint = hint;
        return s;
    };

    m_spots.push_back(make(SpotType::BookEthics,      "Libro Ética",        "Pista: \"Crítica de la razón práctica\" trata sobre la moral."));
    m_spots.push_back(make(SpotType::BookKnowledge,   "Libro Conocimiento", "Pista: \"Crítica de la razón pura\" desarrolla su teoría del conocimiento."));
    m_spots.push_back(make(SpotType::SolarSystem,     "Sistema Solar",      "Pista: Giro copernicano = el sujeto estructura la experiencia (como Copérnico movió el centro)."));
    m_spots.push_back(make(SpotType::Board,           "Pizarra",            "Pista: Sapere aude = atrévete a saber por ti mismo."));
    m_spots.push_back(make(SpotType::Plants,          "Plantas",            "Pista: Fenómeno (lo que aparece a los sentidos) vs nóumeno (en sí)."));

    layoutWorld();
}

void ClassroomScreen::buildKant() {
    Hotspot s;
    s.type   = SpotType::KantNPC;
    s.pos    = kPos_Kant;
    s.radius = kRad_Kant;
    s.hint   = "Iniciar cuestionario (E)";
    m_spots.push_back(s);

    if (!m_kant) {

        const QString sheet = ":/kant_idle.png";
        m_kant = new Kant(sheet, 32,32, 3,4);
        m_scene->addItem(m_kant);
        m_kant->setScale(3);

    }
    m_kant->setPos(kPos_Kant);

    layoutWorld();

    m_kantQueue.clear();
    m_kantQueue.enqueue(Question{
        "1) Seleccione el mandato cuya obligación viene del miedo al castigo o la búsqueda de un premio:",
        {"A) Imperativo hipotético", "B) Imperativo categórico", "C) Ambos", "D) Ninguno"}, 0
    });
    m_kantQueue.enqueue(Question{
        "2) Para Kant, es posible conocer lo que las cosas nos permiten (lo que aparece) a través de nuestros sentidos:",
        {"A) Conocimiento nouménico", "B) Conocimiento fenoménico", "C) Conocimiento empírico", "D) Conocimiento racional"}, 1
    });
    m_kantQueue.enqueue(Question{
        "3) Kant decía que el lema de la Ilustración era \"Sapere aude\":",
        {"A) Sopesa tus acciones", "B) Atrévete a saber por ti mismo", "C) Saber a la fuerza", "D) Someterse al conocimiento"}, 1
    });
    m_kantQueue.enqueue(Question{
        "4) Cambiar el centro del conocimiento del objeto al sujeto se llama:",
        {"A) Subjetivismo", "B) Prejuicio", "C) Giro copernicano", "D) Suerte"}, 2
    });
    m_kantQueue.enqueue(Question{
        "5) La postura conciliadora de Kant respecto a empiristas y racionalistas:",
        {"A) Racionalismo", "B) Empirismo", "C) Criticismo", "D) Escepticismo"}, 2
    });
    m_kantQueue.enqueue(Question{
        "6) Obra que define su epistemología:",
        {"A) Crítica de la razón práctica", "B) Crítica de la razón pura", "C) Crítica del juicio", "D) Crítica fenomenológica"}, 1
    });
}


void ClassroomScreen::ensurePressEHint() {
    if (!m_pressEHint) {
        m_pressEHint = new QGraphicsTextItem(QStringLiteral("Presiona E para interactuar"));
        m_pressEHint->setDefaultTextColor(UiTheme::text());
        m_pressEHint->setFont(UiTheme::fontSmall(true));
        UiTheme::applyGlow(m_pressEHint);
        m_pressEHint->setZValue(10);
        if (m_scene) m_scene->addItem(m_pressEHint);
        m_pressEHint->hide();
    }
}

void ClassroomScreen::updatePressEHint(const QPointF& playerPos) {
    ensurePressEHint();
    const int idx = spotNear(playerPos);
    if (idx < 0) { m_pressEHint->hide(); return; }

    auto& s = m_spots[idx];
    if (s.type == SpotType::KantNPC) {
        if (allPistasVistas()) {
            m_pressEHint->setPlainText("Presiona E para hablar con Kant");
        } else {
            m_pressEHint->setPlainText("Presiona E para hablar con Kant");
        }
    } else {
        m_pressEHint->setPlainText("Presiona E para examinar");
    }

    const QPointF p = s.pos + QPointF(-80, -s.radius - 24);
    m_pressEHint->setPos(p);
    m_pressEHint->show();
}



int ClassroomScreen::spotNear(const QPointF& p) const {
    for (int i=0;i<m_spots.size();++i) {
        const auto& s = m_spots[i];
        if (QLineF(p, s.pos).length() <= kInteractDist) return i;
    }
    return -1;
}

void ClassroomScreen::interactWith(int idx) {
    if (idx<0 || idx>=m_spots.size()) return;
    auto& s = m_spots[idx];

    if (s.type == SpotType::KantNPC) {
        if (!allPistasVistas()) {
            showPanel(
                "Kant: Ve primero a observar todas las pistas del aula.\n"
                "Cuando las conozcas, podremos dialogar.",
                "Pulsa E para continuar"
                );
            return;
        }
        startKantQuiz();
        return;
    }

    s.seen = true;
    showHint(s.hint);
}


int ClassroomScreen::countSeen() const {
    int c = 0;
    for (const auto& s : m_spots) {
        if (s.type != SpotType::KantNPC && s.seen) ++c;
    }
    return c;
}

bool ClassroomScreen::allCluesSeen() const {
    int needed = 0, seen = 0;
    for (const auto& s : m_spots) {
        if (s.type == SpotType::KantNPC) continue;
        ++needed;
        if (s.seen) ++seen;
    }
    return needed > 0 && seen == needed;
}


void ClassroomScreen::startKantQuiz() {
    if (m_quizActive) return;
    if (m_kantQueue.isEmpty()) {
        showPanel("Ya has completado todas las preguntas de Kant.\n¡Bien hecho!",
                  "Pulsa ENTER para salir del aula.");
        m_quizPhase = QuizPhase::Hidden;
        return;
    }
    m_quizActive = true;
    if (m_player) m_player->setState(Robot::State::Idle, true);
    m_quizPhase = QuizPhase::ShowingQuestion;

    m_correctThisMini = 0;

    showNextQuestion();
}


void ClassroomScreen::showNextQuestion() {
    if (m_kantQueue.isEmpty()) {
        m_quizActive = false;
        m_quizDone = true;
        emit quizFinished(m_correctThisMini);
        showPanel("Has respondido las 6 preguntas.\n¡Excelente trabajo!",
                  "Presiona E para cerrar.");
        return;
    }


    const Question q = m_kantQueue.head();
    QString text = q.stem + "\n\n";
    for (int i=0;i<q.options.size();++i) {
        text += QString("%1. %2\n").arg(i+1).arg(q.options[i]);
    }
    showPanel(text, "Responde con 1–4 (A–D).");
}



void ClassroomScreen::submitAnswer(int optionIndex) {
    if (m_kantQueue.isEmpty()) return;
    Question q = m_kantQueue.dequeue();

    const bool ok = (optionIndex == q.correctIndex);
    QString head = ok ? "¡Correcto!\n\n" : "Incorrecto.\n\n";
    QString info = "Explicación breve:\n";

    if (q.stem.startsWith("1)"))      info += "El imperativo hipotético condiciona la acción a un fin (premio/castigo).";
    else if (q.stem.startsWith("2)")) info += "Fenómeno = lo que aparece a los sentidos; nóumeno = cosa en sí.";
    else if (q.stem.startsWith("3)")) info += "Sapere aude = atrévete a usar tu propia razón.";
    else if (q.stem.startsWith("4)")) info += "Giro copernicano: el sujeto aporta las formas del conocer.";
    else if (q.stem.startsWith("5)")) info += "Criticismo: síntesis entre empirismo y racionalismo.";
    else if (q.stem.startsWith("6)")) info += "La ‘Crítica de la razón pura’ expone su teoría del conocimiento.";

    if (ok) ++m_correctThisMini;

    showPanel(head + info, "Pulsa E para la siguiente pregunta.");
    m_waitingNextQuestion = true;
}


void ClassroomScreen::showPanel(const QString& text, const QString& footer) {
    const QRectF r = dialogRectFor(m_scene->sceneRect());

    if (!m_dialogPanel) {
        m_dialogPanel = new QGraphicsRectItem();
        m_dialogPanel->setZValue(20);
        m_scene->addItem(m_dialogPanel);
    }
    m_dialogPanel->setBrush(UiTheme::panelBg());
    m_dialogPanel->setPen(QPen(UiTheme::panelStroke(), 2.0));
    m_dialogPanel->setRect(r);
    m_dialogPanel->show();

    if (!m_dialogText) {
        m_dialogText = new QGraphicsTextItem();
        m_dialogText->setZValue(21);
        m_scene->addItem(m_dialogText);
    }
    m_dialogText->setTextWidth(r.width()-32);
    m_dialogText->setPos(r.left()+16, r.top()+12);
    m_dialogText->setDefaultTextColor(UiTheme::text());
    m_dialogText->setFont(UiTheme::fontMedium(false));
    m_dialogText->setPlainText(text);
    UiTheme::applyGlow(m_dialogText);
    m_dialogText->show();

    if (!m_dialogFooter) {
        m_dialogFooter = new QGraphicsSimpleTextItem();
        m_dialogFooter->setZValue(21);
        m_scene->addItem(m_dialogFooter);
    }
    m_dialogFooter->setText(footer);
    m_dialogFooter->setBrush(UiTheme::accent());
    m_dialogFooter->setPos(r.left()+16, r.bottom()-28);
    m_dialogFooter->setFont(UiTheme::fontSmall(true));
    m_dialogFooter->show();
}

void ClassroomScreen::hidePanel() {
    if (m_dialogPanel)  m_dialogPanel->hide();
    if (m_dialogText)   m_dialogText->hide();
    if (m_dialogFooter) m_dialogFooter->hide();
}

void ClassroomScreen::showHint(const QString& text) {
    showPanel(text, "Pulsa E para cerrar");
}

void ClassroomScreen::hideHint() {
    hidePanel();
}

bool ClassroomScreen::allPistasVistas() const {
    for (const auto& s : m_spots) {
        if (s.type == SpotType::KantNPC) continue;
        if (!s.seen) return false;
    }
    return true;
}

void ClassroomScreen::updateExitHint() {
    if (!m_scene || !m_player) return;

    const QPointF p = m_player->pos();
    const qreal dx = std::abs(p.x() - m_exitSpot.x());
    const qreal dy = std::abs(p.y() - m_exitSpot.y());
    m_nearExit = (std::hypot(dx, dy) <= m_exitRadius);

    if (!m_nearExit) {
        m_scene->hideHintText();
        return;
    }

    if (!m_quizDone) {
        return;
    }

    m_scene->showHintText("Presiona E para salir",
                          m_exitSpot + QPointF(0, -80));
}


