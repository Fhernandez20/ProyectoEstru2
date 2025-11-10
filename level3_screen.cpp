#include "level3_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include "robot.h"
#include "spaceship.h"

#include <QRandomGenerator>
#include <QGraphicsRectItem>

static bool s_seenLevel3Instructions = false;

Level3Screen::Level3Screen(QObject* parent)
    : Screen(parent)
{
    connect(&m_questionTimer, &QTimer::timeout, this, [this]{
        if (!m_roundActive) return;

        if (m_playerTried && !m_hitDone && !m_cpuTried) {
            cpuTryAnswer();
            return;
        }

        m_roundActive = false;
        if (m_feedbackTxt) {
            auto html = m_feedbackTxt->toHtml();
            html += "<div style='margin-top:4px;color:#ffd166'><i>Tiempo agotado</i></div>";
            m_feedbackTxt->setHtml(html);
            m_feedbackTxt->show();
        }
        QTimer::singleShot(m_betweenMs, m_scene, [this]{ finishQuestionAdvance(); });

    });

    // Intento del CPU (reacción retrasada dentro de la misma pregunta)
    connect(&m_cpuTryTimer, &QTimer::timeout, this, [this]{
        if (m_roundActive) cpuTryAnswer();
    });
}

void Level3Screen::onEnter(GameView* view) {
    m_audioOut = new QAudioOutput(this);
    m_musicPlayer = new QMediaPlayer(this);
    m_musicPlayer->setAudioOutput(m_audioOut);
    m_audioOut->setVolume(0.85);

    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);
    if (view) view->setScene(m_scene);

    loadBackground();
    buildWorld();
    buildHUD();
    buildQuestionUI();
    loadBank();

    if (m_teamChosen) {
        applyTeamVisuals();
        if (!s_seenLevel3Instructions) {
            s_seenLevel3Instructions = true;
            showInstructions();
        } else {
            startMatch();
        }
    } else {
        startIntro();
    }

    if (view && view->viewport())
        onResize(view->viewport()->size());
    else
        onResize(QSize(int(m_scene->sceneRect().width()),
                       int(m_scene->sceneRect().height())));
}

void Level3Screen::onExit() {
    m_questionTimer.stop();
    m_cpuTryTimer.stop();

    if (m_scene) {
        m_scene->clear();
        m_scene->deleteLater();
        m_scene = nullptr;
    }
    m_bg = nullptr;
    m_player = nullptr;
    m_cpu = nullptr;
    m_ship = nullptr;

    m_lifeBarItem = nullptr;
    m_cpuLifeBarItem = nullptr;
    m_teamHudTxt = nullptr;

    m_qBG = nullptr;
    m_qTxt = nullptr;
    m_feedbackTxt = nullptr;

    m_introBG = nullptr;
    m_introTxt = nullptr;
    m_instrBG = nullptr;
    m_instrTxt = nullptr;
    if (m_musicPlayer) {
        m_musicPlayer->stop();
    }

}

void Level3Screen::onResize(const QSize& s) {
    if (!m_scene) return;
    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());

    const QRectF r = m_scene->sceneRect();

    constexpr qreal kRobotDX  = 35.0;
    constexpr qreal kGroundUp = 46.0;
    const qreal groundY = r.bottom() - kGroundUp;

    if (m_player) m_player->setPos(r.center().x() - kRobotDX, groundY);
    if (m_cpu)    m_cpu->setPos(r.center().x() + kRobotDX, groundY);

    if (m_ship && m_player) {
        m_ship->setTargetHeightPx(60);
        m_ship->setPos(m_player->pos().x() - 160.0, groundY - 8.0);
        m_ship->setZValue(-10);
    }

    if (m_showingInstructions && m_instrBG && m_instrTxt) {
        const QRectF R = m_scene->sceneRect();
        const qreal W = 560, H = 170;
        const qreal bx = R.center().x() - W/2.0;
        const qreal by = R.bottom() - H - 140.0;

        m_instrBG->setRect(0,0,W,H);
        m_instrBG->setPos(bx, by);

        m_instrTxt->setTextWidth(W-30);
        m_instrTxt->setPos(bx+15, by+15);
    }

    layoutHUD(s);

    if (m_qBG && m_qTxt) repositionQuestionPanel();
}

// ======================= input =======================
void Level3Screen::onKeyPress(int key) {
    if (m_showingInstructions) {
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            hideInstructions();
            startMatch();
            return;
        }
    }

    if (m_showingIntro) {
        if (key == Qt::Key_1 || key == Qt::Key_2) {
            m_playerTeam = (key==Qt::Key_1) ? Team::Empiricist : Team::Rationalist;
            m_cpuTeam    = (key==Qt::Key_1) ? Team::Rationalist : Team::Empiricist;
            m_teamChosen = true;
            applyTeamVisuals();
            m_introBG->hide(); m_introTxt->hide();
            m_showingIntro = false;
            showInstructions();
            return;
        }
    }

    if (m_roundActive && m_buzzOpen && key >= Qt::Key_1 && key <= Qt::Key_4) {
        playerAnswer(key - Qt::Key_1);
        return;
    }

    // Salir al mapa
    if (key == Qt::Key_E) {
        if (nearShip()) { emit requestScreenChange("LevelMap"); return; }
    }
    if (key == Qt::Key_Escape) {
        emit requestScreenChange("LevelMap");
        return;
    }
}

void Level3Screen::onKeyRelease(int) {}

// ======================= Mundo / HUD =======================
void Level3Screen::buildWorld() {
    // Robots (sin initDefaultAnimations; setSkin los cargará)
    m_player = new Robot();  m_scene->addItem(m_player);
    m_player->attachToExternalTicker(m_scene->ticker());
    m_player->setTargetVisualPx(96);
    m_player->setFacing(Robot::Facing::Right);

    m_cpu = new Robot();     m_scene->addItem(m_cpu);
    m_cpu->attachToExternalTicker(m_scene->ticker());
    m_cpu->setTargetVisualPx(96);
    m_cpu->setFacing(Robot::Facing::Left);

    // Nave
    m_ship = new Spaceship();
    m_scene->addItem(m_ship);
    m_ship->loadFrames({":/spaceship_1.png",":/spaceship_2.png",":/spaceship_3.png",
                        ":/spaceship_4.png",":/spaceship_5.png",":/spaceship_6.png"});
    m_ship->setTargetHeightPx(70);
    m_ship->setInteractRadius(100);
    m_ship->startIdle(6);
}

void Level3Screen::buildHUD() {
    // Player armor (izq)
    m_pxLifeBar = QPixmap(":/armor.png");
    if (!m_lifeBarItem) {
        m_lifeBarItem = new QGraphicsPixmapItem();
        m_lifeBarItem->setZValue(1000);
        m_scene->addItem(m_lifeBarItem);
    }
    rebuildLivesHUD();

    // CPU armor (der)
    if (!m_cpuLifeBarItem) {
        m_cpuLifeBarItem = new QGraphicsPixmapItem();
        m_cpuLifeBarItem->setZValue(1000);
        m_scene->addItem(m_cpuLifeBarItem);
    }
    rebuildCpuLivesHUD();

    // Texto “Equipo: …”
    if (!m_teamHudTxt) {
        m_teamHudTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_teamHudTxt->setDefaultTextColor(Qt::yellow);
        m_teamHudTxt->setZValue(1001);
        UiTheme::applyGlow(m_teamHudTxt);
    }
}

void Level3Screen::rebuildLivesHUD() {
    if (!m_scene || m_pxLifeBar.isNull() || !m_lifeBarItem) return;
    constexpr int kFrames = 5;                 // armor.png en 5 bloques
    const int mapIndex[kFrames] = {4,3,2,1,0}; // vidas 0..4 → frame
    const int w = m_pxLifeBar.width(), h = m_pxLifeBar.height();
    const int fw = w / kFrames;
    const int idx = mapIndex[qBound(0, m_lives, 4)];
    m_lifeBarItem->setPixmap(m_pxLifeBar.copy(idx*fw, 0, fw, h));
    layoutHUD(m_scene->sceneRect().size().toSize());
}

void Level3Screen::rebuildCpuLivesHUD() {
    if (!m_cpuLifeBarItem) return;
    QPixmap bar(":/armor.png");
    constexpr int kFrames = 5;
    const int w = bar.width(), h = bar.height();
    const int fw = w / kFrames;
    const int mapIndex[kFrames] = {4,3,2,1,0};
    const int idx = mapIndex[qBound(0, m_cpuLives, 4)];
    m_cpuLifeBarItem->setPixmap(bar.copy(idx*fw, 0, fw, h));
}

void Level3Screen::layoutHUD(const QSize&) {
    const QRectF R = m_scene->sceneRect();
    const qreal m = 28.0;

    if (m_lifeBarItem) m_lifeBarItem->setPos(R.left()+m, R.top()+m);
    if (m_teamHudTxt) {
        m_teamHudTxt->setPos(
            (m_lifeBarItem ? m_lifeBarItem->pos().x() : R.left()+m),
            R.top()+6.0
            );
    }
    if (m_cpuLifeBarItem) {
        const qreal x = R.right() - m - m_cpuLifeBarItem->boundingRect().width();
        m_cpuLifeBarItem->setPos(x, R.top()+m);
    }
}

void Level3Screen::loadBackground() {
    // Fondo para el nivel (Marte)
    m_bg = new Background(QPixmap(":/Misty Rocks.png"));
    m_scene->addItem(m_bg);
    m_bg->fitToRect(m_scene->sceneRect());
}

// ======================= Preguntas =======================
void Level3Screen::buildQuestionUI() {
    // Se crean bajo demanda en startQuestion()
}

void Level3Screen::loadBank() {
    m_bank = {
              {"Para algunos filósofos, el criterio de verdad es la evidencia sensible:",
               {"Empiristas","Criticistas","Racionalistas","Dogmáticos"}, 0},
              {"De las siguientes, una corriente tiende a negar la metafísica y sostener solo fenómenos:",
               {"Racionalistas","Empiristas","Escolásticos","Escépticos"}, 1},
              {"Para quiénes la experiencia es la única fuente del conocimiento:",
               {"Epistemólogos","Racionalistas","Empiristas","Escépticos"}, 2},
              {"Filosofía que sostiene que la razón es la única fuente del conocimiento:",
               {"Epistemólogos","Racionalistas","Empiristas","Escépticos"}, 1},
              {"Filosofía que postula ideas innatas en el sujeto:",
               {"Empiristas","Idealistas","Racionalistas","Innatistas"}, 2},
              {"Seleccione el que NO es racionalista:",
               {"David Hume","John Locke","Nicolas Malebranch","Francis Bacon"}, 0},
              {"Doctrina que establece que todo conocimiento proviene de la razón:",
               {"Empirismo","Criticismo","Racionalismo","Epistemología"}, 2},
              {"Uno de los siguientes postula ideas innatas:",
               {"George Berkeley","David Hume","Leibniz","Hipatía"}, 2},
              };
}

// ======================= Intro / instrucciones =======================
void Level3Screen::startIntro() {
    if (!m_scene) return;
    m_showingIntro = true;

    const QRectF R = m_scene->sceneRect();
    const qreal W = 520, H = 170;
    const qreal bx = R.center().x() - W/2.0;
    const qreal by = R.center().y() - H*0.65;

    if (!m_introBG) {
        m_introBG = m_scene->addRect(QRectF(0,0,W,H),
                                     QPen(QColor(255,255,255,230),1),
                                     QBrush(QColor(0,0,0,200)));
        m_introBG->setZValue(900);
    }
    if (!m_introTxt) {
        m_introTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_introTxt->setZValue(901);
        UiTheme::applyGlow(m_introTxt);
    }

    const QString html =
        "<div style='font-size:18px;margin-bottom:4px'><b>TERCER NIVEL — Epistemefighter</b></div>"
        "<div>Elige tu equipo con <b>1</b> o <b>2</b>:</div>"
        "<div>1) <b>Empiristas</b> (verde)</div>"
        "<div>2) <b>Racionalistas</b> (blanco)</div>";

    m_introBG->setRect(0,0,W,H);
    m_introBG->setPos(bx, by);
    m_introTxt->setHtml(html);
    m_introTxt->setTextWidth(W-30);
    m_introTxt->setDefaultTextColor(UiTheme::text());
    m_introTxt->setPos(bx+15, by+40);

    m_introBG->show();
    m_introTxt->show();
}

void Level3Screen::showInstructions() {
    if (!m_scene) return;
    m_showingInstructions = true;

    const QRectF R = m_scene->sceneRect();
    const qreal W = 560, H = 170;
    const qreal bx = R.center().x() - W/2.0;
    const qreal by = R.bottom() - H - 140.0;  // abajo, sin tapar robots

    if (!m_instrBG) {
        m_instrBG = m_scene->addRect(QRectF(0,0,W,H),
                                     QPen(QColor(255,255,255,230),1),
                                     QBrush(QColor(0,0,0,200)));
        m_instrBG->setZValue(300);
    }
    if (!m_instrTxt) {
        m_instrTxt = m_scene->addText("", UiTheme::fontMedium(true));
        m_instrTxt->setDefaultTextColor(UiTheme::text());
        m_instrTxt->setZValue(301);
        UiTheme::applyGlow(m_instrTxt);
    }

    const QString html =
        "<div style='font-size:18px;margin-bottom:4px'><b>TERCER NIVEL — Epistemefighter</b></div>"
        "<div>• Prioridad al jugador: si aciertas rápido, atacas y pasas.</div>"
        "<div>• Si fallas, el CPU puede intentar dentro del tiempo restante.</div>"
        "<div>• Un solo golpe por pregunta. Gana quien deje al otro en 0.</div>"
        "<div style='margin-top:6px'>Pulsa <b>ENTER</b> para empezar.</div>";

    // showInstructions()
    m_instrBG->setRect(0,0,W,H);
    m_instrBG->setPos(bx, by);
    m_instrBG->show();

    m_instrTxt->setHtml(html);
    m_instrTxt->setTextWidth(W-30);
    m_instrTxt->setPos(bx+15, by+15);     // ← igual que preguntas (dentro del panel)
    m_instrTxt->show();
}

void Level3Screen::hideInstructions() {
    if (m_instrBG)  m_instrBG->hide();
    if (m_instrTxt) m_instrTxt->hide();
    m_showingInstructions = false;
}

// ======================= Combate: nueva lógica =======================
void Level3Screen::startMatch() {
    m_qIndex   = -1;
    m_qPlayed  = 0;

    if (m_player) { m_player->setState(Robot::State::Idle, true); m_player->setVisible(true); }
    if (m_cpu)    { m_cpu->setState(Robot::State::Idle, true);    m_cpu->setVisible(true);    }

    startQuestion();
}

void Level3Screen::startQuestion() {
    if (m_qPlayed >= m_qTotal) {
        endMatch(m_cpuLives < m_lives);
        return;
    }

    // Reset de flags
    // Reset de flags
    m_playerTried = false;
    m_cpuTried    = false;
    m_playerCorrect = false;
    m_cpuCorrect    = false;
    m_hitDone     = false;
    m_roundActive = true;
    m_buzzOpen    = true;


    // Selección/HTML
    m_qIndex = m_qPlayed % m_bank.size();
    const auto& Q = m_bank[m_qIndex];

    if (!m_qBG) {
        m_qBG = m_scene->addRect(QRectF(),
                                 QPen(QColor(255,255,255,220),1),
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
                       "<div>1) %2</div><div>2) %3</div><div>3) %4</div><div>4) %5</div>")
                       .arg(Q.q).arg(Q.opts.value(0)).arg(Q.opts.value(1)).arg(Q.opts.value(2)).arg(Q.opts.value(3));

    m_qTxt->setHtml(html);
    repositionQuestionPanel();
    m_qBG->show(); m_qTxt->show();

    // Timers
    m_questionTimer.start(m_msPerQuestion);
    m_cpuTryTimer.setSingleShot(true);
    m_cpuTryTimer.start(800); // el CPU intentará a los 800 ms, si cabe
}

void Level3Screen::playerAnswer(int ans) {
    if (!m_roundActive || !m_buzzOpen) return;

    m_playerTried = true;
    const int correct = m_bank[m_qIndex].correct;

    if (ans == correct) {
        // ✅ Jugador acierta
        m_hitDone = true;
        m_buzzOpen = false;
        m_playerCorrect = true;   // ← CLAVE: marcar acierto del jugador
        refreshFeedback();

        m_cpuTryTimer.stop();     // cancelar intento del CPU en esta pregunta

        // Golpe: CPU recibe daño, jugador ataca
        if (m_cpu)    m_cpu->playHurt();
        if (m_player) m_player->playAttack();

        // Restar vida CPU y HUD
        m_cpuLives = qMax(0, m_cpuLives - 1);
        rebuildCpuLivesHUD();

        // KO del CPU en esta misma pregunta (dejar ver el golpe antes)
        if (m_cpuLives <= 0) {
            QTimer::singleShot(m_hitAnimMs, m_scene, [this]{ handleKO(true); });
            return; // no avances pregunta
        }

        // Sin KO: esperar animación + pausa y avanzar
        m_roundActive = false;
        QTimer::singleShot(m_hitAnimMs + m_betweenMs, m_scene, [this]{
            finishQuestionAdvance();
        });

    } else {
        // ❌ Jugador falla: cerrar su turno y dar espacio al CPU
        m_buzzOpen = false;
        m_playerCorrect = false;  // explícito por claridad
        refreshFeedback();

        // Si queda tiempo y el CPU no intentó aún, que intente pronto
        const int remains = m_questionTimer.remainingTime();
        if (remains > 300 && !m_cpuTried && !m_hitDone) {
            m_cpuTryTimer.setSingleShot(true);
            m_cpuTryTimer.start(250);
        }
        // Si no hay tiempo, el timeout resolverá la ronda.
    }
}

void Level3Screen::cpuTryAnswer() {
    if (!m_roundActive || m_cpuTried || m_hitDone) return;
    m_cpuTried = true;

    // Prioridad al jugador: si aún no intentó, el CPU reintenta pronto (si queda tiempo)
    if (!m_playerTried) {
        const int remains = m_questionTimer.remainingTime();
        if (remains > 350) {
            m_cpuTryTimer.start(300);
            m_cpuTried = false; // reintenta luego
            return;
        }
    }

    // Probabilidad de acierto del CPU (55%)
    const bool correct = (QRandomGenerator::global()->bounded(100) < 55);
    m_cpuCorrect = correct;
    refreshFeedback();

    if (correct) {
        m_hitDone = true;
        m_roundActive = false;

        // Animaciones: ataque CPU y daño jugador por delante
        if (m_cpu)    m_cpu->playAttack();
        if (m_player) {
            m_player->setZValue(15);
            m_player->playHurt();
        }

        // Actualiza vidas LOCALMENTE primero para decidir KO en esta misma ronda
        m_lives = qMax(0, m_lives - 1);
        rebuildLivesHUD();
        emit requestAddLife(-1); // sincroniza hacia afuera

        // KO inmediato si llegó a 0
        if (m_lives <= 0) {
            QTimer::singleShot(m_hitAnimMs, m_scene, [this] {
                handleKO(false); // jugador pierde
            });
            return; // no programes avances extra
        }

        // Sin KO: espera animación + pequeña pausa, restaura Z y avanza
        QTimer::singleShot(m_hitAnimMs + m_betweenMs, m_scene, [this] {
            if (m_player) m_player->setZValue(0);
            finishQuestionAdvance();
        });

    } else {
        // CPU falla: si el jugador ya falló también, avanzamos con una breve pausa
        if (m_playerTried) {
            m_roundActive = false;
            QTimer::singleShot(m_betweenMs, m_scene, [this] {
                finishQuestionAdvance();
            });
        }
        // Si el jugador no había intentado, dejamos que el jugador o el timeout decidan
    }
}

void Level3Screen::finishQuestionAdvance() {
    if (m_qBG)  m_qBG->hide();
    if (m_qTxt) m_qTxt->hide();
    if (m_feedbackTxt) m_feedbackTxt->hide();

    m_questionTimer.stop();
    m_cpuTryTimer.stop();

    m_qPlayed++;
    startQuestion();
}

void Level3Screen::handleKO(bool playerWon) {
    if (m_gameOver) return;
    m_roundActive = false;

    // Oculta UI de pregunta para que no tape la muerte
    if (m_qBG)         m_qBG->hide();
    if (m_qTxt)        m_qTxt->hide();
    if (m_feedbackTxt) m_feedbackTxt->hide();

    Robot* loser  = playerWon ? m_cpu    : m_player;
    Robot* winner = playerWon ? m_player : m_cpu;

    if (winner) winner->setState(Robot::State::Idle, /*force=*/true);
    if (loser)  loser->setZValue(20);

    // Duración de watchdog ≈ duración esperada de la animación de muerte
    const int ddFrames = 8;                // debe coincidir con kDDFrames()
    const int fps      = 10;               // debe coincidir con setFPS(...)
    const int approxMs = (1000 / fps) * ddFrames + 300;

    bool connected = false;
    if (loser) {
        connected = QObject::connect(
            loser, &Robot::deathFinished,
            this, [this, playerWon]{
                showFinalResult(playerWon);
            },
            Qt::SingleShotConnection
            );
        loser->playDeath(/*hideWhenDone=*/false);
    }

    // Watchdog: si no hay loser o no llega la señal, cerramos igual
    QTimer::singleShot(connected ? approxMs : 400, m_scene, [this, playerWon]{
        if (!m_gameOver) showFinalResult(playerWon);
    });
}



void Level3Screen::endMatch(bool playerWon) {
    auto* t = m_scene->addText(playerWon ? "¡Ganaste el combate!" : "Perdiste el combate",
                               UiTheme::fontLarge(true));
    t->setDefaultTextColor(playerWon ? Qt::green : Qt::red);
    t->setZValue(1200);
    const QRectF R = m_scene->sceneRect();
    t->setPos(R.center().x() - t->boundingRect().width()/2.0, R.top() + 90.0);

    // 🔓 Desbloquear Jupiter si ganó
    if (playerWon) {
        emit quizFinished(m_correctThisMini);
        emit requestUnlockPlanet("Jupiter");
    }

    // Regresar al mapa
    QTimer::singleShot(1600, this, [this]{ emit requestScreenChange("LevelMap"); });
}


// ======================= Utilidades =======================
void Level3Screen::repositionQuestionPanel() {
    if (!m_scene || !m_qBG || !m_qTxt) return;

    const QRectF R = m_scene->sceneRect();
    const qreal pad  = 16.0;
    const qreal maxW = qMin<qreal>(R.width() - 220.0, 560.0); // angosto para no tapar

    m_qTxt->setTextWidth(maxW - 2*pad);
    const QRectF tbr = m_qTxt->boundingRect();

    const qreal boxW = tbr.width()  + 2*pad;
    const qreal boxH = tbr.height() + 2*pad;

    const qreal bottomMargin = 160.0; // arriba del suelo, no tapa robots
    const qreal boxX = R.center().x() - boxW/2.0;
    const qreal boxY = R.bottom() - boxH - bottomMargin;

    m_qBG->setRect(QRectF(0,0,boxW,boxH));
    m_qBG->setPos(boxX, boxY);
    m_qTxt->setPos(boxX + pad, boxY + pad);

    // Feedback debajo del panel de pregunta
    if (!m_feedbackTxt) {
        m_feedbackTxt = m_scene->addText("", UiTheme::fontMedium(false));
        m_feedbackTxt->setDefaultTextColor(UiTheme::text());
        m_feedbackTxt->setZValue(202);
        UiTheme::applyGlow(m_feedbackTxt);
    }
    refreshFeedback();
    m_qBG->show(); m_qTxt->show(); m_feedbackTxt->show();

    if (m_feedbackTxt) {
        const qreal gap = 10.0;
        m_feedbackTxt->setTextWidth(tbr.width());
        m_feedbackTxt->setPos(boxX + 16.0, boxY + boxH + gap);
    }


}

bool Level3Screen::nearShip() const {
    if (!m_ship || !m_player) return false;
    return m_ship->canInteractWith(m_player);
}

void Level3Screen::setLives(int lives) {
    lives = qBound(0, lives, 4);
    if (m_lives == lives) return;
    m_lives = lives;
    rebuildLivesHUD();
}

void Level3Screen::applyTeamVisuals() {
    if (m_teamHudTxt) {
        m_teamHudTxt->setPlainText(
            QString("Equipo: %1")
                .arg(m_playerTeam==Team::Empiricist ? "Empirista" : "Racionalista"));
    }

    // Recrea para evitar mezcla de animaciones y aplica skins
    if (m_player) { m_scene->removeItem(m_player); m_player->deleteLater(); m_player=nullptr; }
    if (m_cpu)    { m_scene->removeItem(m_cpu);    m_cpu->deleteLater();    m_cpu=nullptr; }

    m_player = new Robot();  m_scene->addItem(m_player);
    m_player->attachToExternalTicker(m_scene->ticker());
    m_player->setTargetVisualPx(96);
    m_player->setFacing(Robot::Facing::Right);
    m_player->setSkin(m_playerTeam==Team::Rationalist ? Robot::Skin::White
                                                        : Robot::Skin::DefaultGreen);

    m_cpu = new Robot();     m_scene->addItem(m_cpu);
    m_cpu->attachToExternalTicker(m_scene->ticker());
    m_cpu->setTargetVisualPx(96);
    m_cpu->setFacing(Robot::Facing::Left);
    m_cpu->setSkin(m_cpuTeam==Team::Rationalist ? Robot::Skin::White
                                                  : Robot::Skin::DefaultGreen);

    // Coloca al centro
    const QRectF r = m_scene->sceneRect();
    constexpr qreal kRobotDX  = 45;
    constexpr qreal kGroundUp = 46.0;
    const qreal groundY = r.bottom() - kGroundUp;
    m_player->setPos(r.center().x() - kRobotDX, groundY);
    m_cpu->setPos   (r.center().x() + kRobotDX, groundY);

    if (m_ship) {
        m_ship->setTargetHeightPx(60);
        m_ship->setPos(m_player->pos().x() - 160.0, groundY - 8.0);
        m_ship->setZValue(-10);
    }

    // Estado visible
    m_player->setState(Robot::State::Idle, /*force=*/true);
    m_player->setVisible(true);
    m_cpu->setState(Robot::State::Idle, /*force=*/true);
    m_cpu->setVisible(true);

    layoutHUD(r.size().toSize());
}

void Level3Screen::refreshFeedback() {
    if (!m_feedbackTxt) return;

    auto tag = [](const QString& who, const QString& state, const QString& color){
        return QString("<b>%1:</b> <span style='color:%3'>%2</span>")
        .arg(who, state, color);
    };

    // Estado jugador
    QString jp;
    if (m_playerCorrect)       jp = tag("Jugador", "acertó", "#6eff6e");
    else if (m_playerTried)    jp = tag("Jugador", "falló",   "#ff6e6e");
    else                       jp = tag("Jugador", "pendiente", "#cccccc");

    // Estado CPU
    QString cp;
    if (m_cpuCorrect)          cp = tag("CPU", "acertó", "#6eff6e");
    else if (m_cpuTried)       cp = tag("CPU", "falló",   "#ff6e6e");
    else                       cp = tag("CPU", "pendiente", "#cccccc");

    m_feedbackTxt->setHtml(QString("%1 &nbsp;&nbsp;|&nbsp;&nbsp; %2").arg(jp, cp));
}

void Level3Screen::showFinalResult(bool won) {
    // Limpia música previa
    if (m_musicPlayer) m_musicPlayer->stop();

    // Determinar canción según equipo ganador
    bool ganadorEsEmpirista = false;

    // Si ganó el jugador
    if (won) {
        ganadorEsEmpirista = (m_playerTeam == Team::Empiricist);
    }
    // Si ganó CPU
    else {
        ganadorEsEmpirista = (m_cpuTeam == Team::Empiricist);
    }

    // Seleccionar música
    if (m_musicPlayer) {
        if (ganadorEsEmpirista) {
            // Iron Maiden
            m_audioOut->setVolume(100);

            m_musicPlayer->setSource(QUrl::fromLocalFile("C:/Users/fdhg0/ProyectoEstru2/Music/hallowed.mp3"));
        } else {
            m_audioOut->setVolume(100);

            m_musicPlayer->setSource(QUrl::fromLocalFile("C:/Users/fdhg0/ProyectoEstru2/Music/ofortuna.mp3"));
        }

        m_musicPlayer->play();
    }

    if (m_gameOver) return;
    m_gameOver = true;
    m_won = won;

    const QRectF R = m_scene->sceneRect();
    const qreal W = 520, H = 180;
    const qreal bx = R.center().x() - W/2.0;
    const qreal by = R.center().y() - H/2.0;

    if (!m_resultBG) {
        m_resultBG = m_scene->addRect(QRectF(0,0,W,H),
                                      QPen(QColor(255,255,255,230), 1.0),
                                      QBrush(QColor(0,0,0,200)));
        m_resultBG->setZValue(800);
    }
    if (!m_resultTxt) {
        m_resultTxt = m_scene->addText("", UiTheme::fontLarge(true));
        m_resultTxt->setZValue(801);
        UiTheme::applyGlow(m_resultTxt);
    }

    m_resultBG->setRect(0,0,W,H);
    m_resultBG->setPos(bx, by);
    m_resultBG->show();

    const QString title = won ? "¡GANASTE!" : "PERDISTE";
    const QString sub   = won ? "¡Victoria por KO!" : "Derrota";

    m_resultTxt->setDefaultTextColor(won ? UiTheme::accent() : QColor("#FF6347"));
    m_resultTxt->setPlainText(QString("%1\n%2").arg(title, sub));

    // Centrar texto dentro del panel
    const qreal tx = bx + (W - m_resultTxt->boundingRect().width())/2.0;
    const qreal ty = by + 24;
    m_resultTxt->setPos(tx, ty);
    m_resultTxt->show();

    // Salida después de 2.5 s (ajusta el destino a tu router real)
    QTimer::singleShot(13000, m_scene, [this]{
        if (m_won) {
            emit requestUnlockPlanet("Jupiter"); // 🔓
        }
        emit requestScreenChange("LevelMap");    // ⬅️ volver al mapa
    });
}

