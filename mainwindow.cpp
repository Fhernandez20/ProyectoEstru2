#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "level_map_screen.h"  // << nuevo
#include "level_ciencia_screen.h"
#include <QKeyEvent>
#include <QTimer>
#include <QDebug>
#include "team_select_screen.h"

#include "gameview.h"
#include "gamescene.h"
#include "screen.h"
#include "level1_screen.h"
#include "level2_screen.h"
#include "level3_screen.h"
#include "level_arte_screen.h"  // 👈 agrega esta línea
#include "level_politica_screen.h"   // 👈 añade el include
#include "level_historia_screen.h"
#include "game_theme.h"
#include "level4_screen.h"
#include "hallway_screen.h"
#include "classroom_screen.h"
#include "laboratorio_screen.h"
#include "result_screen.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    UiTheme::init();

    setFocusPolicy(Qt::StrongFocus);   // 🔧 MainWindow recibe las teclas

    view = new GameView(this);
    setCentralWidget(view);

    // Pantalla inicial = Nivel 1
    switchTo(std::make_unique<Level1Screen>(this));
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::switchTo(std::unique_ptr<Screen> next)
{
    if (currentScreen) {
        disconnect(currentScreen.get(), nullptr, this, nullptr);
        currentScreen->onExit();
    }
    currentScreen = std::move(next);
    if (currentScreen) {
        connectScreenSignals(currentScreen.get());
        currentScreen->onEnter(view);
    }
}
void MainWindow::connectScreenSignals(Screen* s) {
    connect(s, &Screen::requestScreenChange, this, &MainWindow::switchToByName);
    connect(s, &Screen::requestAddLife,      this, &MainWindow::onAddLife);

    if (auto* l2 = dynamic_cast<Level2Screen*>(s)) {
        connect(l2, &Level2Screen::unlockPlanet, this, [this](const QString& planet){
            m_unlockedPlanets.insert(planet);
            m_pendingPlanetUnlock = planet;
        });
    }

    if (auto* l3 = dynamic_cast<Level3Screen*>(s)) {
        connect(l3, &Level3Screen::requestUnlockPlanet, this, [this](const QString& planet){
            m_unlockedPlanets.insert(planet);
            m_pendingPlanetUnlock = planet;
        });
    }

    // 🔴 NUEVO: conexiones para escuchar el total correcto al terminar cada mini
    if (auto* la = dynamic_cast<LevelArteScreen*>(s)) {
        connect(la, &LevelArteScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }
    if (auto* lp = dynamic_cast<LevelPoliticaScreen*>(s)) {
        connect(lp, &LevelPoliticaScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }
    if (auto* lh = dynamic_cast<LevelHistoriaScreen*>(s)) {
        connect(lh, &LevelHistoriaScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }
    if (auto* lc = dynamic_cast<LevelCienciaScreen*>(s)) {
        connect(lc, &LevelCienciaScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }

    // MainWindow::connectScreenSignals(Screen* s)
    if (auto* l4 = dynamic_cast<Level4Screen*>(s)) {
        // ✅ guarda progreso cuando Level4 avise que ya entró a la base
        connect(l4, &Level4Screen::enteredBase, this, [this]{
            m_enteredBaseL4 = true;
        });
    }
    if (auto* l3s = dynamic_cast<Level3Screen*>(s)) {
        connect(l3s, &Level3Screen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }
    if (auto* cls = dynamic_cast<ClassroomScreen*>(s)) {
        connect(cls, &ClassroomScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }
    if (auto* lbs = dynamic_cast<LaboratorioScreen*>(s)) {
        connect(lbs, &LaboratorioScreen::quizFinished, this, &MainWindow::onMiniQuizFinished);
    }


    // (no se requiere branch especial extra para L3)
}


void MainWindow::onAddLife(int delta) {
    m_lives += delta;
    if (m_lives < 0) m_lives = 0;
    if (m_lives > kMaxLives) m_lives = kMaxLives;

    // Si estamos en Level2, actualiza su HUD inmediatamente
    if (currentScreen) {
        if (auto* l2 = dynamic_cast<Level2Screen*>(currentScreen.get())) {
            l2->setLives(m_lives);
        }
        if (auto* l3 = dynamic_cast<Level3Screen*>(currentScreen.get()))
            l3->setLives(m_lives);

    }
}


// MainWindow.cpp
void MainWindow::switchToByName(const QString& name) {
    if (name == "Level1") {
        switchTo(std::make_unique<Level1Screen>(this));
        return;
    }

    if (name == "Level2") {
        auto next = std::make_unique<Level2Screen>(this);
        Level2Screen* raw = next.get();

        // Siempre sincroniza HUD:
        raw->setLives(m_lives);

        // Si vienes de un mini, calcula delta y súmalo al ciclo ANTES de entrar
        if (m_lastWasMini) {
            int delta = m_lives - m_livesBeforeMini;
            if (delta < 0) delta = 0;       // por si acaso
            // Suma al total de ciclo (exponiendo un setter sencillo):
            // (ver abajo: addCycleLives)
            raw->onMiniReturnedAddCycleLives(delta);
            m_lastWasMini = false;
        }

        // Ahora sí entra (onEnter) —> ahí se evalúa cierre de ciclo y popup
        switchTo(std::move(next));
        return;
    }

    if (name == "TeamSelect") {
        auto next = std::make_unique<TeamSelectScreen>(this);
        TeamSelectScreen* ts = next.get();

        // Conectar TeamSelect → Level3 (única vez por instancia)
        connect(ts, &TeamSelectScreen::teamChosen, this, [this](bool isRationalist){
            m_teamChosen = true;
            m_teamRationalist = isRationalist;

            auto l3 = std::make_unique<Level3Screen>(this);
            Level3Screen* raw = l3.get();
            raw->setLives(m_lives);
            raw->setRationalist(isRationalist);
            switchTo(std::move(l3));
        });


        switchTo(std::move(next));
        return;
    }



    if (name == "Level3") {
        // si aún no ha elegido equipo, primero pásalo por TeamSelect
        if (!m_teamChosen) { switchToByName("TeamSelect"); return; }

        auto next = std::make_unique<Level3Screen>(this);
        auto* raw = next.get();
        raw->setLives(m_lives);                    // mismas vidas que trae de L2
        raw->setRationalist(m_teamRationalist);    // aplica equipo (blanco/verde)
        switchTo(std::move(next));
        return;
    }
    // MainWindow::switchToByName(const QString& name)
    if (name == "Level4") {
        auto next = std::make_unique<Level4Screen>(this);
        auto* raw = next.get();

        // ✅ pasa el estado persistente a la pantalla nueva
        raw->setHasEnteredBase(m_enteredBaseL4);

        switchTo(std::move(next));
        return;
    }




    // Acepta ambos ids si tu Level2 emite "LevelMap"
    if (name == "LevelMap" || name == "Map") {
        auto next = std::make_unique<LevelMapScreen>(this);
        auto* map = next.get();

        // 1) Aplica TODOS los desbloqueos persistidos (sin “celebrar”)
        if (!m_unlockedPlanets.isEmpty()) {
            int delay = 20;
            for (const QString& p : std::as_const(m_unlockedPlanets)) {
                QTimer::singleShot(delay, map, [map, p]{ map->unlockPlanet(p); });
                delay += 20;
            }
        }

        // 2) “Celebra” SOLO el último pendiente → el hint aparece sobre ese planeta
        if (!m_pendingPlanetUnlock.isEmpty()) {
            QTimer::singleShot(120, map, [map, planet=m_pendingPlanetUnlock]{
                map->unlockPlanet(planet); // mostrará “¡Nuevo destino desbloqueado!” en el correcto
            });
            m_pendingPlanetUnlock.clear();
        }

        switchTo(std::move(next));
        return;
    }

    if (name == "HallwayScreen" || name == "Hallway") {
        switchTo(std::make_unique<HallwayScreen>(this));
        return;
    }
    if (name == "ClassroomScreen" || name == "Classroom") {
        switchTo(std::make_unique<ClassroomScreen>(this));
        return;
    }
    if (name == "LaboratorioScreen" || name == "Laboratorio") {
        switchTo(std::make_unique<LaboratorioScreen>(this));
        return;
    }
    if (name == "ResultScreen" || name == "Result") {
        switchTo(std::make_unique<ResultScreen>(this));
        return;
    }

    // Minijuegos: marca que vienes de mini
    if (name == "Door1") { m_lastWasMini = true; m_livesBeforeMini = m_lives; switchTo(std::make_unique<LevelArteScreen>(this));     return; }
    if (name == "Door2") { m_lastWasMini = true; m_livesBeforeMini = m_lives; switchTo(std::make_unique<LevelPoliticaScreen>(this)); return; }
    if (name == "Door3") { m_lastWasMini = true; m_livesBeforeMini = m_lives; switchTo(std::make_unique<LevelHistoriaScreen>(this)); return; }
    if (name == "Door4") { m_lastWasMini = true; m_livesBeforeMini = m_lives; switchTo(std::make_unique<LevelCienciaScreen>(this));  return; }

}


void MainWindow::keyPressEvent(QKeyEvent* e) {
    if (currentScreen) currentScreen->onKeyPress(e->key());
    QMainWindow::keyPressEvent(e);
}

void MainWindow::keyReleaseEvent(QKeyEvent* e) {
    if (e->isAutoRepeat()) return;     // 🔧 evita falsas “soltadas”
    if (currentScreen) currentScreen->onKeyRelease(e->key());
    QMainWindow::keyReleaseEvent(e);
}

void MainWindow::resizeEvent(QResizeEvent* ev)
{
    QMainWindow::resizeEvent(ev);
    if (currentScreen && centralWidget()) {
        auto* gv = qobject_cast<QGraphicsView*>(centralWidget());
        if (gv && gv->viewport()) {
            currentScreen->onResize(gv->viewport()->size());
        }
    }
}

void MainWindow::showEvent(QShowEvent* ev) {
    QMainWindow::showEvent(ev);
    QTimer::singleShot(0, this, [this]{
        if (!currentScreen) return;
        if (auto* gv = qobject_cast<QGraphicsView*>(centralWidget())) {
            if (gv->viewport()) currentScreen->onResize(gv->viewport()->size());
        }
    });
}

void MainWindow::onMiniQuizFinished(int correctInMini) {
    if (correctInMini < 0) correctInMini = 0;
    m_totalCorrectRun += correctInMini;
    // Aquí podrías añadir debug o actualizar algún HUD global si lo deseas:
    // qDebug() << "[RUN] correctas +" << correctInMini << "=> total" << m_totalCorrectRun;
}
