#include "laboratorio_screen.h"
#include "DescartesNPC.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "game_theme.h"

#include <algorithm>
#include <cmath>

static QPointF kPos_MesaEvidencia   = QPointF(100, 400);
static QPointF kPos_MesaAnalisis    = QPointF(250, 450);
static QPointF kPos_MesaSintesis    = QPointF(450, 400);
static QPointF kPos_MesaEnumeracion = QPointF(600, 400);
static QPointF kPos_Descartes       = QPointF(750, 500);

namespace {
constexpr double kInteractDist = 60.0;
static constexpr qreal kHintRadius = 90.0;


QRectF dialogRectFor(const QRectF& sceneRect) {
    const double w = std::min(820.0, sceneRect.width() - 80.0);
    const double h = 220.0;
    const double x = sceneRect.center().x() - w/2.0;
    const double y = sceneRect.top() + 40.0;
    return {x,y,w,h};
}
}

LaboratorioScreen::LaboratorioScreen(QObject* parent) : Screen(parent) {
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    connect(&m_inputTimer, &QTimer::timeout, this, &LaboratorioScreen::handleContinuousInput);
    m_inputTimer.setInterval(16);

    m_questions[0] = Question{
        "1) Son los pasos o razones de la duda metódica:",
        {"A) Los sentidos nos engañan",
         "B) La existencia del genio maligno",
         "C) Imposibilidad de diferenciar vigilia del sueño",
         "D) Todas son correctas"},
        3
    };
    m_questions[1] = Question{
        "2) Una de las cuatro reglas del método en Descartes:",
        {"A) Hipótesis", "B) Deducción", "C) Evidencia", "D) Inducción"},
        2
    };
    m_questions[2] = Question{
        "3) En relación con los datos experimentales que otorgan los sentidos, Descartes define:",
        {"A) Son una fuente confiable para conocer",
         "B) Desconfianza de lo que los sentidos nos proporcionan",
         "C) Son complementarios",
         "D) Son determinantes"},
        1
    };
    m_questions[3] = Question{
        "4) Solo debemos aceptar como verdadero lo EVIDENTE, CLARO y DISTINTO:",
        {"A) René Descartes","B) David Hume","C) George Berkeley","D) Aristóteles"},
        0
    };
    m_questions[4] = Question{
        "5) En cuanto a la certeza del conocimiento, René Descartes afirma:",
        {"A) Es preciso dudar","B) Debemos confiar ciegamente","C) Nada es importante","D) Todo es posible"},
        0
    };
}

void LaboratorioScreen::onEnter(GameView* view) {
    if (view) view->setScene(m_scene);

    // Fondo
    m_bg = new Background(QPixmap(":/laboratorio.png"));
    m_scene->addItem(m_bg);
    m_bg->fitToRect(m_scene->sceneRect());

    buildWorld();
    buildHotspots();
    buildDescartes();
    layoutWorld();

    if (m_player) m_player->attachToExternalTicker(m_scene->ticker());
    if (view && view->viewport()) onResize(view->viewport()->size());

    const QString intro =
        "Descartes:\n"
        "Bienvenido al Laboratorio de la duda.\n"
        "Visita en orden las cuatro mesas: 1) Evidencia  2) Análisis  3) Síntesis  4) Enumeración.\n"
        "En cada mesa tendrás UNA pregunta. Al terminar, vuelve conmigo para la última.\n";
    showPanel(intro, "Pulsa E para continuar");
    m_phase = Phase::Intro;

    m_inputTimer.start();
}

void LaboratorioScreen::onExit() {
    m_inputTimer.stop();
    hidePanel();
    if (m_scene) m_scene->hideHintText();
    if (m_player) m_player->detachExternalTicker();
}

void LaboratorioScreen::onResize(const QSize& s) {
    if (!m_scene || s.width()<=0 || s.height()<=0) return;
    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    layoutWorld();

    if (m_dialogPanel) {
        auto r = dialogRectFor(m_scene->sceneRect());
        m_dialogPanel->setRect(r);
        if (m_dialogText)   { m_dialogText->setPos(r.left()+16, r.top()+12); m_dialogText->setTextWidth(r.width()-32); }
        if (m_dialogFooter) { m_dialogFooter->setPos(r.left()+16, r.bottom()-28); }
    }
}

void LaboratorioScreen::buildWorld() {
    m_player = new Robot();
    m_scene->addItem(m_player);
    m_player->setZValue(5);
    m_player->setTargetVisualPx(96);
    m_player->setFPS(6);
    m_player->initDefaultAnimations(6,3,6);
    m_player->setState(Robot::State::Idle, true);
    m_player->setFacing(Robot::Facing::Right);
}

void LaboratorioScreen::buildHotspots() {
    m_spots.clear();

    auto make = [&](SpotType t, const QString& hint, const QString& resPath, qreal scale)->Hotspot{
        Hotspot s;
        s.type   = t;
        s.pos    = m_scene->sceneRect().center();
        s.radius = 36.0;
        s.hint   = hint;

        if (!resPath.isEmpty()) {
            QPixmap px(resPath);
            if (!px.isNull()) {
                s.sprite = new QGraphicsPixmapItem(px);
                s.sprite->setZValue(2);
                s.sprite->setScale(scale);

                s.sprite->setOffset(-px.width()/2.0, -px.height()/2.0);



                m_scene->addItem(s.sprite);

            }
        }
        return s;
    };

    m_spots.push_back(make(SpotType::MesaEvidencia,   "EVIDENCIA: Acepta solo lo claro y distinto.",        ":/mesaEvidencia.png",   0.85));
    m_spots.push_back(make(SpotType::MesaAnalisis,    "ANÁLISIS: Divide el problema en partes.",            ":/mesaAnalisis.png",    0.85));
    m_spots.push_back(make(SpotType::MesaSintesis,    "SÍNTESIS: Reconstruye de lo simple a lo complejo.",  ":/mesaSintesis.png",    0.85));
    m_spots.push_back(make(SpotType::MesaEnumeracion, "ENUMERACIÓN: Revisa y enumera para no omitir nada.",":/mesaEnumeracion.png", 0.85));
}

void LaboratorioScreen::buildDescartes() {
    Hotspot s;
    s.type   = SpotType::DescartesNPC;
    s.pos    = m_scene->sceneRect().center();
    s.radius = 42.0;
    s.hint   = "Hablar con Descartes (E)";
    m_spots.push_back(s);

    // Idle anim del NPC
    QPixmap sheet(":/descartes_idle.png");
    if (!sheet.isNull()) {
        m_descartes = new DescartesNPC(sheet, 5);
        m_descartes->setZValue(7);
        m_descartes->setScale(0.35);
        m_scene->addItem(m_descartes);
        m_descartes->setBasePos(kPos_Descartes);
    }
}

void LaboratorioScreen::layoutWorld() {
    const QRectF r = m_scene->sceneRect();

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

    for (auto& s : m_spots) {
        switch (s.type) {
        case SpotType::MesaEvidencia:   s.pos = kPos_MesaEvidencia;   break;
        case SpotType::MesaAnalisis:    s.pos = kPos_MesaAnalisis;    break;
        case SpotType::MesaSintesis:    s.pos = kPos_MesaSintesis;    break;
        case SpotType::MesaEnumeracion: s.pos = kPos_MesaEnumeracion; break;
        case SpotType::DescartesNPC:    s.pos = kPos_Descartes;       break;
        }
        if (s.sprite) s.sprite->setPos(s.pos);
    }

    if (m_descartes) m_descartes->setBasePos(kPos_Descartes);
}

void LaboratorioScreen::onKeyPress(int key) {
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
        if (!m_quizActive) emit requestScreenChange("HallwayScreen");
        return;
    }

    if (key == Qt::Key_E) {
        const bool anyPanelVisible = (m_dialogPanel && m_dialogPanel->isVisible());
        if (anyPanelVisible && !(m_quizActive && !m_waitingNext)) {
            if (m_phase == Phase::Intro) {
                hidePanel();
                m_phase = Phase::Evidencia;
            } else if (m_quizActive && m_waitingNext) {
                m_waitingNext = false;
                hidePanel();
                gotoNextPhase();
            } else {
                hidePanel();
            }
            return;
        }

        if (m_phase == Phase::Intro) {
            hidePanel();
            m_phase = Phase::Evidencia;
            return;
        }

        if (m_quizActive && m_waitingNext) {
            m_waitingNext = false;
            hidePanel();
            gotoNextPhase();
            return;
        }

        if (!m_quizActive) {
            const int idx = spotNear(m_player ? m_player->pos() : QPointF());
            if (idx >= 0) { interactWith(idx); return; }
        }
        return;
    }


    if (m_quizActive && !m_waitingNext) {
        if (key == Qt::Key_1 || key == Qt::Key_A) { submitAnswer(0); return; }
        if (key == Qt::Key_2 || key == Qt::Key_B) { submitAnswer(1); return; }
        if (key == Qt::Key_3 || key == Qt::Key_C) { submitAnswer(2); return; }
        if (key == Qt::Key_4 || key == Qt::Key_D) { submitAnswer(3); return; }
    }
}

void LaboratorioScreen::onKeyRelease(int key) {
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

void LaboratorioScreen::handleContinuousInput() {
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

        updatePressEHint(m_player->pos());
        if (m_quizFinished) tryExitToHallway();
    }
}

void LaboratorioScreen::ensurePressEHint() {
    if (!m_pressEHint) {
        m_pressEHint = new QGraphicsTextItem("Presiona E para interactuar");
        m_pressEHint->setDefaultTextColor(UiTheme::text());
        m_pressEHint->setFont(UiTheme::fontSmall(true));
        UiTheme::applyGlow(m_pressEHint);
        m_pressEHint->setZValue(20);
        m_scene->addItem(m_pressEHint);
        m_pressEHint->hide();
    }
}

void LaboratorioScreen::updatePressEHint(const QPointF& playerPos) {
    ensurePressEHint();
    const int idx = spotNear(playerPos);
    if (idx < 0) { m_pressEHint->hide(); return; }

    const auto& s = m_spots[idx];

    bool canTalkToDescartes = (m_phase == Phase::DescartesFinal || m_phase == Phase::Done);
    if (s.type == SpotType::DescartesNPC && !canTalkToDescartes) {
        m_pressEHint->setPlainText("Visita primero las 4 mesas en orden");
    } else {
        m_pressEHint->setPlainText("Presiona E para interactuar");
    }

    QRectF vis = spotVisualRect(s);

    QSizeF th = m_pressEHint->boundingRect().size();

    qreal x = vis.center().x() - th.width() / 2.0;
    qreal y = vis.top() - th.height() - 8.0;

    const QRectF sr = m_scene->sceneRect();
    if (y < sr.top() + 4.0) y = sr.top() + 4.0;

    m_pressEHint->setPos(x, y);
    m_pressEHint->show();

}

int LaboratorioScreen::spotNear(const QPointF& p) const {
    int best = -1;
    qreal bestDist2 = std::numeric_limits<qreal>::max();

    for (int i = 0; i < m_spots.size(); ++i) {
        const auto& s = m_spots[i];

        const QRectF vis = spotVisualRect(s);
        const QPointF c  = vis.center();

        const qreal rx   = vis.width()  * 0.5;
        const qreal ry   = vis.height() * 0.5;
        const qreal rad  = std::max<std::remove_const_t<qreal>>(std::max(rx, ry), kInteractDist);

        const qreal dx = p.x() - c.x();
        const qreal dy = p.y() - c.y();
        const qreal d2 = dx*dx + dy*dy;

        if (d2 <= (rad * rad)) {
            if (d2 < bestDist2) { bestDist2 = d2; best = i; }
        }
    }
    return best;
}


void LaboratorioScreen::interactWith(int idx) {
    if (idx<0 || idx>=m_spots.size()) return;
    auto& s = m_spots[idx];

    switch (m_phase) {
    case Phase::Evidencia:
        if (s.type == SpotType::MesaEvidencia) { m_seenEvidencia = true; startCurrentPhaseQuestion(); }
        else showPanel("Primero ve a la mesa de EVIDENCIA.", "Pulsa E para continuar");
        break;

    case Phase::Analisis:
        if (s.type == SpotType::MesaAnalisis) { m_seenAnalisis = true; startCurrentPhaseQuestion(); }
        else showPanel("Sigue el orden: ahora toca ANÁLISIS.", "Pulsa E para continuar");
        break;

    case Phase::Sintesis:
        if (s.type == SpotType::MesaSintesis) { m_seenSintesis = true; startCurrentPhaseQuestion(); }
        else showPanel("Ahora ve a la mesa de SÍNTESIS.", "Pulsa E para continuar");
        break;

    case Phase::Enumeracion:
        if (s.type == SpotType::MesaEnumeracion) { m_seenEnumeracion = true; startCurrentPhaseQuestion(); }
        else showPanel("Toca la mesa de ENUMERACIÓN.", "Pulsa E para continuar");
        break;

    case Phase::DescartesFinal:
        if (s.type == SpotType::DescartesNPC) { startCurrentPhaseQuestion(); }
        else showPanel("Ya puedes hablar con Descartes.", "Pulsa E para continuar");
        break;

    case Phase::Intro:
    case Phase::Done:
        break;
    }
}

void LaboratorioScreen::startCurrentPhaseQuestion() {
    if (m_quizActive) return;
    if (m_phase == Phase::Evidencia) m_correctThisMini = 0;
    m_quizActive = true;
    showCurrentQuestion();
}

void LaboratorioScreen::showCurrentQuestion() {
    int qi = 0;
    switch (m_phase) {
    case Phase::Evidencia:       qi = 0; break;
    case Phase::Analisis:        qi = 1; break;
    case Phase::Sintesis:        qi = 2; break;
    case Phase::Enumeracion:     qi = 3; break;
    case Phase::DescartesFinal:  qi = 4; break;
    default: return;
    }

    const Question& q = m_questions[qi];
    QString text = q.stem + "\n\n";
    for (int i=0;i<q.options.size();++i) {
        text += QString("%1. %2\n").arg(i+1).arg(q.options[i]);
    }
    showPanel(text, "Responde con 1–4");
}

void LaboratorioScreen::submitAnswer(int optionIndex) {
    // Índice por fase
    int qi = 0;
    switch (m_phase) {
    case Phase::Evidencia:       qi = 0; break;
    case Phase::Analisis:        qi = 1; break;
    case Phase::Sintesis:        qi = 2; break;
    case Phase::Enumeracion:     qi = 3; break;
    case Phase::DescartesFinal:  qi = 4; break;
    default: return;
    }

    const Question& q = m_questions[qi];
    const bool ok = (optionIndex == q.correctIndex);
    if (ok) ++m_correctThisMini;


    QString head = ok ? "¡Correcto!\n\n" : "Incorrecto.\n\n";
    QString info = "Punto clave:\n";

    if (qi==0) info += "La duda metódica examina sentidos, sueño y genio maligno.";
    else if (qi==1) info += "Regla cartesiana: Evidencia (aceptar solo lo claro y distinto).";
    else if (qi==2) info += "Descartes desconfía de los sentidos como base segura del saber.";
    else if (qi==3) info += "Lo claro y distinto es criterio de verdad (cartesiano).";
    else if (qi==4) info += "Dudar conduce a la certeza (pienso, luego existo).";

    showPanel(head + info, "Pulsa E para continuar");
    m_waitingNext = true;
}

void LaboratorioScreen::gotoNextPhase() {
    m_quizActive = false;

    switch (m_phase) {
    case Phase::Evidencia:      m_phase = Phase::Analisis; break;
    case Phase::Analisis:       m_phase = Phase::Sintesis; break;
    case Phase::Sintesis:       m_phase = Phase::Enumeracion; break;
    case Phase::Enumeracion:    m_phase = Phase::DescartesFinal; break;
    case Phase::DescartesFinal:
        m_phase = Phase::Done;
        m_quizFinished = true;
        if (m_phase == Phase::DescartesFinal) {
            m_quizActive = false;
            m_phase = Phase::Done;
            emit quizFinished(m_correctThisMini);
        }
        showPanel("¡Has concluido el Laboratorio de la duda!\nAhora puedes salir caminando hacia la izquierda.",
                  "Pulsa E para cerrar");
        m_waitingNext = true;
        return;
    case Phase::Intro:
    case Phase::Done:
        break;
    }
}

void LaboratorioScreen::showPanel(const QString& text, const QString& footer) {
    const QRectF r = dialogRectFor(m_scene->sceneRect());

    if (!m_dialogPanel) {
        m_dialogPanel = new QGraphicsRectItem();
        m_dialogPanel->setZValue(20);
        m_dialogPanel->setBrush(UiTheme::panelBg());
        m_dialogPanel->setPen(QPen(UiTheme::panelStroke(), 2.0));
        m_scene->addItem(m_dialogPanel);
    }
    m_dialogPanel->setRect(r);
    m_dialogPanel->show();

    if (!m_dialogText) {
        m_dialogText = new QGraphicsTextItem();
        m_dialogText->setDefaultTextColor(UiTheme::text());
        m_dialogText->setZValue(21);
        UiTheme::applyGlow(m_dialogText);
        m_scene->addItem(m_dialogText);
    }
    m_dialogText->setTextWidth(r.width()-32);
    m_dialogText->setPos(r.left()+16, r.top()+12);
    m_dialogText->setPlainText(text);
    m_dialogText->setDefaultTextColor(UiTheme::text());
    m_dialogText->setFont(UiTheme::fontLarge(true));
    UiTheme::applyGlow(m_dialogText);
    m_dialogText->show();

    if (!m_dialogFooter) {
        m_dialogFooter = new QGraphicsTextItem();
        m_dialogFooter->setDefaultTextColor(UiTheme::text());
        m_dialogFooter->setFont(UiTheme::fontSmall(true));
        m_dialogFooter->setZValue(21);
        m_scene->addItem(m_dialogFooter);
        UiTheme::applyGlow(m_dialogFooter);
    }
    m_dialogFooter->setPlainText(footer);
    m_dialogFooter->setPos(r.left()+16, r.bottom()-28);
    m_dialogFooter->show();
}

void LaboratorioScreen::hidePanel() {
    if (m_dialogPanel)  m_dialogPanel->hide();
    if (m_dialogText)   m_dialogText->hide();
    if (m_dialogFooter) m_dialogFooter->hide();
}

void LaboratorioScreen::tryExitToHallway() {
    if (!m_scene || !m_player) return;
    const QRectF r = m_scene->sceneRect();
    if (m_player->pos().x() <= r.left() + 80.0) {
        emit requestScreenChange("HallwayScreen");
    }
}
QRectF LaboratorioScreen::spotVisualRect(const Hotspot& s) const {
    if (s.sprite) {
        return s.sprite->mapToScene(s.sprite->boundingRect()).boundingRect();
    }
    const qreal d = s.radius * 2.0;
    return QRectF(s.pos.x() - s.radius, s.pos.y() - s.radius, d, d);
}
