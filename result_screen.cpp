#include "result_screen.h"
#include "mainwindow.h"
#include "game_theme.h"
#include "gameview.h"
#include "gamescene.h"
#include "background.h"

#include <QFont>
#include <QDir>
#include <QKeyEvent>
#include <QBrush>
#include <QPixmap>
#include "mainwindow.h"
#include <fstream>
#include <sstream>

// ---------------- ctor ----------------
ResultScreen::ResultScreen(MainWindow* owner)
    : Screen(owner), m_owner(owner)
{
    // Crea tu propia escena (igual que Level4Screen)
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);
}

// ---------------- lifecycle ----------------
void ResultScreen::onEnter(GameView* view) {
    UiTheme::init();
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);
    if (view) view->setScene(m_scene);

    // Fondo (mismo patrón que L3 para mantener estética)
    m_bg = new Background(QPixmap(":/BackGround.png"));
    m_scene->addItem(m_bg);
    m_bg->fitToRect(m_scene->sceneRect());


    // Título
    m_title = m_scene->addText("¡YA TERMINASTE EL JUEGO!");
    m_title->setDefaultTextColor(UiTheme::accentGold());
    m_title->setFont(UiTheme::fontLarge(true));
    UiTheme::applyGlow(m_title);

    // Campo nombre
    m_nameEdit = new QLineEdit();
    m_nameEdit->setPlaceholderText("Ingresa tu nombre para el ranking");
    m_nameEdit->setMaxLength(24);
    m_nameEdit->setFixedWidth(420);

    m_saveBtn = new QPushButton("Guardar y ver ranking");
    connect(m_saveBtn, &QPushButton::clicked, this, &ResultScreen::saveAndShowRanking);

    m_nameProxy = m_scene->addWidget(m_nameEdit);
    m_btnProxy  = m_scene->addWidget(m_saveBtn);

    // ✅ Hacer que el proxy pueda recibir foco
    m_nameProxy->setFlag(QGraphicsItem::ItemIsFocusable, true);

    // ✅ Permitir que el LineEdit reciba teclado
    m_nameEdit->setFocusPolicy(Qt::StrongFocus);
    m_nameEdit->setAttribute(Qt::WA_InputMethodEnabled, true);

    // ✅ Dar foco explícito al LineEdit
    m_nameEdit->setFocus(Qt::OtherFocusReason);

    // ✅ Asegurar que GameView no robe el teclado
    if (view && view->viewport()) {
        view->viewport()->setFocusProxy(m_nameEdit);
    }


    // ✅ Asegurar que el GameView no le robe el teclado
    if (view && view->viewport()) {
        view->viewport()->setFocusProxy(m_nameEdit);
    }

    // Mensajes
    m_savedMsg = m_scene->addText("");
    m_savedMsg->setDefaultTextColor(UiTheme::text());
    m_savedMsg->setFont(UiTheme::fontSmall(true));

    m_rankingText = m_scene->addText("");
    m_rankingText->setDefaultTextColor(UiTheme::text());
    m_rankingText->setFont(UiTheme::fontMedium(false));

    // Botón "Ver logros"
    // --- Botón de Logros (esquina superior derecha) ---
    m_achBtn = new QPushButton("Logros");
    m_achBtn->setFixedWidth(110);
    m_achBtn->setFocusPolicy(Qt::NoFocus); // no molestar el LineEdit
    m_achBtnProxy = m_scene->addWidget(m_achBtn);
    connect(m_achBtn, &QPushButton::clicked, this, &ResultScreen::showAchievementsPopup);



    // Acomoda todo según el tamaño actual de la vista
    if (view && view->viewport()) onResize(view->viewport()->size());
}

void ResultScreen::onExit() {
    // Limpia widgets embebidos y textos
    if (m_nameProxy) { m_scene->removeItem(m_nameProxy); delete m_nameEdit;  m_nameProxy=nullptr; m_nameEdit=nullptr; }
    if (m_btnProxy ) { m_scene->removeItem(m_btnProxy ); delete m_saveBtn;   m_btnProxy =nullptr; m_saveBtn =nullptr; }
    if (m_title    ) { m_scene->removeItem(m_title   ); delete m_title;      m_title=nullptr; }
    if (m_savedMsg ) { m_scene->removeItem(m_savedMsg); delete m_savedMsg;   m_savedMsg=nullptr; }
    if (m_rankingText){ m_scene->removeItem(m_rankingText); delete m_rankingText; m_rankingText=nullptr; }
    if (m_bg       ) { m_scene->removeItem(m_bg      ); delete m_bg;         m_bg=nullptr; }
}

void ResultScreen::onResize(const QSize& s) {
    if (s.width()<=0 || s.height()<=0) return;
    m_scene->setSceneRect(0,0,s.width(), s.height());
    if (m_bg) m_bg->setPos(m_scene->sceneRect().topLeft());

    const QRectF r = m_scene->sceneRect();
    if (m_title) m_title->setPos(r.center().x() - m_title->boundingRect().width()/2.0, r.top() + 70);

    // Formulario (si aún existe)
    const qreal totalW = 420;
    if (m_nameProxy) m_nameProxy->setPos(r.center().x()-totalW/2.0, r.center().y()-10);
    if (m_btnProxy ) m_btnProxy ->setPos(r.center().x()-totalW/2.0, r.center().y()+52);

    // Botón de logros
    if (m_achBtnProxy) {
        const qreal w = m_achBtnProxy->boundingRect().width();
        m_achBtnProxy->setPos(r.right() - w - 16, r.top() + 12);
    }

    // Popup (si está abierto)
    if (m_achPanel && m_achPanel->isVisible()) {
        const qreal W=420, H=300;
        const qreal x=r.center().x()-W/2.0, y=r.center().y()-H/2.0;
        m_achPanel->setRect(0,0,W,H);
        m_achPanel->setPos(x,y);
        if (m_achText) { m_achText->setTextWidth(W-30); m_achText->setPos(x+15,y+15); }
        if (m_achCloseProxy) {
            const qreal bw=m_achCloseProxy->boundingRect().width();
            const qreal bh=m_achCloseProxy->boundingRect().height();
            m_achCloseProxy->setPos(x+W-bw-12, y+H-bh-12);
        }
    }

    // ⛔ Si el ranking ya está fijado, NO recalculemos su posición
    if (m_rankingPinned) {
        if (m_rankingText) m_rankingText->setPos(m_rankingFixedPos);
        if (m_savedMsg)    m_savedMsg->setPos(m_savedMsgFixedPos);
        return;
    }

    // Solo si aún no está fijado (antes de guardar):
    if (!m_achOpen && !m_rankingPinned) {
        if (m_savedMsg)   m_savedMsg->setPos(r.center().x()-200, r.center().y()+100);
        if (m_rankingText)m_rankingText->setPos(r.center().x()-260, r.center().y()+140);
    }
}

// ---------------- ranking I/O (fstream + quicksort) ----------------
QString ResultScreen::rankingPath() const {
    // Archivo plano junto al ejecutable
    return QDir::currentPath() + "/ranking.txt";
}

void ResultScreen::loadRanking(const QString& path, QVector<Entry>& out) {
    out.clear();
    std::ifstream fin(path.toStdString());
    if (!fin.good()) return;

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        auto pos = line.rfind('|');              // Formato: Nombre|123
        if (pos == std::string::npos) continue;
        QString name = QString::fromStdString(line.substr(0, pos));
        int score = 0;
        try { score = std::stoi(line.substr(pos+1)); } catch (...) { score = 0; }
        out.push_back({name, score});
    }
}

void ResultScreen::saveRanking(const QString& path, const QVector<Entry>& in) {
    std::ofstream fout(path.toStdString(), std::ios::trunc);
    for (const auto& e : in) {
        fout << e.name.toStdString() << "|" << e.score << "\n";
    }
}

int ResultScreen::partition(QVector<Entry>& a, int l, int r) {
    int pivot = a[r].score; // descendente
    int i = l - 1;
    for (int j = l; j < r; ++j) {
        if (a[j].score >= pivot) { ++i; std::swap(a[i], a[j]); }
    }
    std::swap(a[i+1], a[r]);
    return i+1;
}

void ResultScreen::quickSort(QVector<Entry>& a, int l, int r) {
    if (l >= r) return;
    int p = partition(a, l, r);
    quickSort(a, l, p-1);
    quickSort(a, p+1, r);
}

QString ResultScreen::toFixedWidthTable(const QVector<Entry>& a, int maxRows) {
    QString out = "TABLERO DEL CONOCIMIENTO (Respuestas Correctas)\n";
    out += "-----------------------------------------------\n";

    int n = std::min(maxRows, int(a.size()));   // ✅ FIX

    for (int i = 0; i < n; ++i) {
        out += QString("%1. %2 — %3 pts\n")
                   .arg(i+1, 2)
                   .arg(a[i].name.left(22))
                   .arg(a[i].score);
    }
    return out;
}


// ---------------- slot: guardar y mostrar ----------------
void ResultScreen::saveAndShowRanking() {
    if (!m_owner) return;

    // Bloquea múltiples envíos en la misma run
    if (m_committed) return;

    const QString name = m_nameEdit ? m_nameEdit->text().trimmed() : QString();
    if (name.isEmpty()) {
        if (m_savedMsg) m_savedMsg->setPlainText("Ingresa un nombre válido.");
        return;
    }

    const int score = m_owner->m_totalCorrectRun;

    QVector<Entry> entries;
    const QString path = rankingPath();
    loadRanking(path, entries);

    entries.push_back({name, score});
    if (!entries.isEmpty()) quickSort(entries, 0, entries.size()-1);
    saveRanking(path, entries);

    m_committed = true;                 // ← marca como ya guardado
    if (m_savedMsg) {
        m_savedMsg->setDefaultTextColor(UiTheme::accent());
        m_savedMsg->setPlainText(QString("¡Guardado! %1 — %2 pts").arg(name).arg(score));
    }

    if (m_rankingText) {
        m_rankingText->setPlainText(toFixedWidthTable(entries));
    }

    // Mover el mensaje de guardado un poco más arriba y centrar el leaderboard
    if (m_savedMsg) {
        const QRectF r = m_scene->sceneRect();
        m_savedMsg->setPos(r.center().x() - 160, r.center().y() + 60); // más arriba
    }
    if (m_rankingText) {
        const QRectF r = m_scene->sceneRect();
        m_rankingText->setPos(r.center().x() - 260, r.center().y() + 100); // centrado visual
    }

    // Reemplaza el formulario por el ranking
    showRankingAtFormSpot();
}

void ResultScreen::showRankingAtFormSpot()
{
    if (!m_scene || !m_rankingText) return;
    const QRectF r = m_scene->sceneRect();

    // 1) Mensaje de guardado
    if (m_savedMsg) {
        QPointF pos(r.center().x() - m_savedMsg->boundingRect().width()/2.0,
                    r.center().y() - 40);
        m_savedMsg->setPos(pos);
        m_savedMsg->show();
        m_savedMsgFixedPos = pos;        // ← guardar fijo
    }

    // 2) Leaderboard centrado UNA VEZ
    QPointF rankPos(r.center().x() - m_rankingText->boundingRect().width()/2.0,
                    r.center().y() + 10);
    m_rankingText->setPos(rankPos);
    m_rankingText->show();
    m_rankingFixedPos = rankPos;         // ← guardar fijo
    m_rankingPinned   = true;            // ← marcar fijado

    // ----- 3) Ocultar / eliminar el formulario -----
    if (m_nameProxy) {
        m_scene->removeItem(m_nameProxy);
        delete m_nameEdit;
        m_nameProxy=nullptr;
        m_nameEdit=nullptr;
    }
    if (m_btnProxy ) {
        m_scene->removeItem(m_btnProxy );
        delete m_saveBtn;
        m_btnProxy =nullptr;
        m_saveBtn =nullptr;
    }
}
void ResultScreen::showAchievementsPopup() {
    if (!m_scene) return;
    setRankingVisible(false);

    if (!m_achPanel) {
        // Panel base
        m_achPanel = m_scene->addRect(QRectF(), QPen(QColor(255,255,255,220),1),
                                      QBrush(QColor(0,0,0,200)));
        m_achPanel->setZValue(900);

        // Texto de logros
        m_achText = m_scene->addText("", UiTheme::fontMedium(true));
        m_achText->setDefaultTextColor(UiTheme::text());
        m_achText->setZValue(901);
        UiTheme::applyGlow(m_achText);

        // Botón cerrar
        m_achCloseBtn = new QPushButton("Cerrar");
        m_achCloseBtn->setFixedWidth(90);
        m_achCloseProxy = m_scene->addWidget(m_achCloseBtn);
        m_achCloseProxy->setZValue(902);
        connect(m_achCloseBtn, &QPushButton::clicked, this, &ResultScreen::hideAchievementsPopup);
    }
    if (m_achText) m_achText->setHtml(buildAchievementsText());

    m_achOpen = true;                 // ← marca abierto
    if (m_rankingText) m_rankingText->hide();
    if (m_savedMsg)    m_savedMsg->hide();

    // Posiciona el popup sin desplazar ranking (onResize lo respeta por el guard)
    onResize(m_scene->sceneRect().size().toSize());

    if (m_achPanel)      m_achPanel->show();
    if (m_achText)       m_achText->show();
    if (m_achCloseProxy) m_achCloseProxy->show();

}

void ResultScreen::hideAchievementsPopup() {
    if (m_achPanel)      m_achPanel->hide();
    if (m_achText)       m_achText->hide();
    if (m_achCloseProxy) m_achCloseProxy->hide();

    m_achOpen = false;              // ← marca cerrado
    if (m_rankingText) m_rankingText->show();
    if (m_savedMsg)    m_savedMsg->show();

    // Recoloca ranking/mensaje ahora que ya no hay popup
    onResize(m_scene->sceneRect().size().toSize());

}


QString ResultScreen::buildAchievementsText() const {
    // Usa lo que ya expone MainWindow (getter existente)
    const int total = m_owner ? m_owner->totalCorrectRun() : 0;

    QStringList lines;
    lines << "<div style='font-size:18px;margin-bottom:6px'><b>Logros obtenidos</b></div>";
    lines << "• <b>Fin del viaje:</b> Completaste el juego (llegaste a la pantalla de resultados).";

    if (total >= 1)
        lines << QString("• <b>Primer acierto:</b> Sumaste tu 1.ª respuesta correcta (Total: %1).").arg(total);
    if (total >= 10)
        lines << QString("• <b>Erudito:</b> 10+ respuestas correctas acumuladas (Total: %1).").arg(total);
    if (total >= 20)
        lines << QString("• <b>Sabio interestelar:</b> 20+ respuestas correctas (Total: %1).").arg(total);

    if (m_owner && m_owner->m_lives == m_owner->maxLives())
        lines << "• <b>Superviviente espacial:</b> Completaste la run sin perder vidas.";

    if (m_owner && m_owner->unlockedPlanetsCount() == 4)
        lines << "• <b>Maestro del mapa:</b> Desbloqueaste todos los planetas.";

    if (m_owner && m_owner->hasUnlocked("Jupiter"))
        lines << "• <b>Explorador de Júpiter:</b> Llegaste al planeta final.";

    return "<div style='line-height:1.4'>" + lines.join("<br/>") + "</div>";
}

void ResultScreen::setRankingVisible(bool on) {
    if (m_rankingText) m_rankingText->setVisible(on);
    if (m_savedMsg)    m_savedMsg->setVisible(on);
}

