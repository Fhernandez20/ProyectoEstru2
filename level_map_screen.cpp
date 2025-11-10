#include "level_map_screen.h"
#include "gamescene.h"
#include "gameview.h"
#include "background.h"
#include <QFileInfo>
#include <QGraphicsTextItem>
#include <QtMath>
#include <QPen>

static QPixmap scaledH(const QPixmap& px, int h) {
    if (px.isNull()) return px;
    return px.scaledToHeight(h, Qt::FastTransformation);
}

LevelMapScreen::LevelMapScreen(QObject* parent) : Screen(parent) {
    m_scene = new GameScene(this);
    m_scene->setSceneRect(0,0,1280,720);

    // Fondo
    QPixmap bg = loadPx(":/BackGround.png","BackGround.png");
    m_bg = new Background(bg);
    m_scene->addItem(m_bg);

    buildGraph();

    updateSelectionVisuals();

    connect(&m_input, &QTimer::timeout, this, []{});
    m_input.setInterval(16);
}

QPixmap LevelMapScreen::loadPx(const QString& resPath, const QString& fallbackPath) {
    QPixmap px(resPath);
    if (px.isNull() && QFileInfo::exists(fallbackPath))
        px = QPixmap(fallbackPath);
    if (px.isNull()) {
        QImage img(120,120,QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(70,70,70));
        px = QPixmap::fromImage(img);
    }
    return px;
}

// ============ Construcción del Grafo ============
int LevelMapScreen::addNode(const QString& id, const QString& route, bool locked,
                            const QString& resPath, const QString& fallback,
                            int targetHeight, const QPointF& logicalPos)
{
    QPixmap px = loadPx(resPath, fallback);
    px = scaledH(px, targetHeight);

    auto* it = new QGraphicsPixmapItem(px);
    it->setTransformationMode(Qt::FastTransformation);
    it->setZValue(10);
    it->setOffset(-px.width()/2.0, -px.height()/2.0);
    m_scene->addItem(it);

    Node n;
    n.id = id;
    n.route = route;
    n.locked = locked;
    n.item = it;
    n.logicalPos = logicalPos;
    n.targetScale = 1.0;
    m_nodes.push_back(n);

    int idx = int(m_nodes.size()) - 1;
    m_indexById.insert(id, idx);
    return idx;
}

void LevelMapScreen::addEdge(const QString& aId, const QString& bId) {
    int a = m_indexById.value(aId, -1);
    int b = m_indexById.value(bId, -1);
    if (a < 0 || b < 0 || a == b) return;

    auto* line = new QGraphicsLineItem();
    line->setZValue(5);
    QPen pen(Qt::white);
    pen.setStyle(Qt::DashLine);
    pen.setWidthF(2.0);
    pen.setCosmetic(true);
    pen.setColor(QColor(255,255,255,180));
    line->setPen(pen);
    m_scene->addItem(line);

    Edge e;
    e.a = a; e.b = b; e.line = line;
    m_edges.push_back(e);
}

void LevelMapScreen::buildGraph() {
    m_nodes.clear();
    m_edges.clear();
    m_indexById.clear();


    addNode("Moon",         "Level1",     false, ":/Moon.png",            "Moon.png",            130, QPointF(0.20, 0.60));
    addNode("spaceStation", "Level2",     false, ":/spaceStationMap.png", "spaceStationMap.png", 140, QPointF(0.40, 0.55));
    addNode("Mars",         "TeamSelect", true,  ":/Mars.png",            "Mars.png",            150, QPointF(0.60, 0.52));
    addNode("Jupiter",      "Level4",     true, ":/Jupiter.png",         "Jupiter.png",         170, QPointF(0.80, 0.50));

    addEdge("Moon", "spaceStation");
    addEdge("spaceStation", "Mars");
    addEdge("Mars", "Jupiter");

    m_current = m_indexById.value("Moon", 0);
    m_prev = -1;

    for (auto& n : m_nodes) {
        if (n.item) n.item->setOpacity(n.locked ? 0.4 : 1.0);
    }

    layoutAll();
}

void LevelMapScreen::onEnter(GameView* view) {
    view->setScene(m_scene);
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    onResize(view->viewport()->size());
    m_input.start();

    m_scene->showHintText("A/D navega conexiones • E viajar • ESC volver",
                          QPointF(m_scene->sceneRect().center().x(),
                                  m_scene->sceneRect().top()+40));
}

void LevelMapScreen::onExit() {
    m_input.stop();
    m_scene->hideHintText();
}

void LevelMapScreen::onResize(const QSize& viewSize) {
    if (viewSize.width()<=0 || viewSize.height()<=0) return;
    m_scene->setSceneRect(0,0,viewSize.width(), viewSize.height());
    if (m_bg) m_bg->fitToRect(m_scene->sceneRect());
    layoutAll();
}

void LevelMapScreen::layoutAll() {
    layoutNodes();
    layoutEdges();
    updateSelectionVisuals();
}

void LevelMapScreen::layoutNodes() {
    const QRectF r = m_scene->sceneRect();

    for (auto& n : m_nodes) {
        if (!n.item) continue;

        const qreal cx = r.left() + r.width()  * n.logicalPos.x();
        const qreal cy = r.top()  + r.height() * n.logicalPos.y();

        n.item->setPos(QPointF(cx, cy));
    }
}

void LevelMapScreen::layoutEdges() {
    for (auto& e : m_edges) {
        if (!e.line) continue;
        if (e.a < 0 || e.b < 0) continue;

        auto* A = m_nodes[e.a].item;
        auto* B = m_nodes[e.b].item;
        if (!A || !B) continue;

        QPointF aPos = A->pos();
        QPointF bPos = B->pos();
        e.line->setLine(QLineF(aPos, bPos));
    }
}

void LevelMapScreen::updateSelectionVisuals() {
    for (int i=0; i<(int)m_nodes.size(); ++i) {
        auto& n = m_nodes[i];
        if (!n.item) continue;

        const bool sel = (i == m_current);
        n.item->setZValue(sel ? 20 : 10);
        n.item->setScale(sel ? 1.15 : 1.00);
        n.item->setOpacity(n.locked ? 0.4 : 1.0);
    }
}

// ============ Vecinos ============
QVector<int> LevelMapScreen::neighborsOf(int nodeIndex) const {
    QVector<int> out;
    if (nodeIndex < 0 || nodeIndex >= (int)m_nodes.size()) return out;

    for (const auto& e : m_edges) {
        if (e.a == nodeIndex) out.push_back(e.b);
        else if (e.b == nodeIndex) out.push_back(e.a);
    }
    return out;
}

// ============ Navegación ============
void LevelMapScreen::selectNextNeighbor(int dir) {
    QVector<int> neigh = neighborsOf(m_current);
    if (neigh.isEmpty()) {
        int N = (int)m_nodes.size();
        m_prev = -1;
        m_current = (m_current + (dir > 0 ? 1 : -1) + N) % N;
        updateSelectionVisuals();
        return;
    }

    // Ordenar vecinos por ángulo alrededor del nodo actual
    const QPointF cpos = m_nodes[m_current].item ? m_nodes[m_current].item->pos() : QPointF(0,0);
    struct NE { int idx; qreal ang; };
    QVector<NE> ordered; ordered.reserve(neigh.size());
    for (int v : neigh) {
        const QPointF p = m_nodes[v].item ? m_nodes[v].item->pos() : QPointF(0,0);
        const QPointF d = p - cpos;
        qreal ang = std::atan2(d.y(), d.x()); // -pi..pi
        ordered.push_back({v, ang});
    }
    std::sort(ordered.begin(), ordered.end(),
              [](const NE& a, const NE& b){ return a.ang < b.ang; });

    // Buscar la posición del vecino desde el que llegamos (m_prev)
    int posFromPrev = -1;
    if (m_prev >= 0) {
        for (int i = 0; i < ordered.size(); ++i) {
            if (ordered[i].idx == m_prev) { posFromPrev = i; break; }
        }
    }

    int pickPos;
    if (posFromPrev >= 0) {
        pickPos = (posFromPrev + (dir > 0 ? 1 : -1) + ordered.size()) % ordered.size();
    } else {
        pickPos = (dir > 0 ? 0 : (ordered.size() - 1));
    }

    int nextIdx = ordered[pickPos].idx;
    m_prev = m_current;
    m_current = nextIdx;
    updateSelectionVisuals();
}


void LevelMapScreen::travelToCurrent() {
    if (m_current < 0 || m_current >= (int)m_nodes.size()) return;
    const Node& n = m_nodes[m_current];
    if (n.locked) {
        if (n.item) m_scene->showHintText("Bloqueado por ahora", n.item->pos() + QPointF(0,-80));
        return;
    }
    emit requestScreenChange(n.route);
}

void LevelMapScreen::onKeyPress(int key) {
    m_keys.insert(key);

    if (key == Qt::Key_A || key == Qt::Key_Left) {
        selectNextNeighbor(-1);
    } else if (key == Qt::Key_D || key == Qt::Key_Right) {
        selectNextNeighbor(+1);
    } else if (key == Qt::Key_E || key == Qt::Key_Return || key == Qt::Key_Enter) {
        travelToCurrent();
        return;
    } else if (key == Qt::Key_Escape) {
        emit requestScreenChange("Level1");
        return;
    }
}


void LevelMapScreen::onKeyRelease(int key) {
    m_keys.remove(key);
}

void LevelMapScreen::unlockPlanet(const QString& name) {
    const int i = m_indexById.value(name, -1);
    if (i < 0) return;

    auto& n = m_nodes[i];
    n.locked = false;
    if (n.item) {
        n.item->setOpacity(1.0);
        n.item->setScale(1.35);
        QTimer::singleShot(160, [it=n.item]{ it->setScale(1.0); });
    }

    m_current = i;
    m_prev = -1;

    layoutAll();

    if (m_scene && n.item) {
        QTimer::singleShot(0, [this, pos=n.item->pos()]{
            m_scene->showHintText("¡Nuevo destino desbloqueado!", pos + QPointF(0,-80));
        });
    }
}
