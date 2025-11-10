#pragma once
#include "screen.h"
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QGraphicsPixmapItem>
#include <QGraphicsLineItem>
#include <QMap>
#include <QVector>
#include <QPointF>
#include <vector>

class GameScene;
class GameView;
class Background;

class LevelMapScreen : public Screen {
    Q_OBJECT
public:
    explicit LevelMapScreen(QObject* parent=nullptr);
    ~LevelMapScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;

    void onKeyPress(int key) override;
    void onKeyRelease(int key) override;
    void onResize(const QSize& viewSize) override;

public slots:
    void unlockPlanet(const QString& name);

private:
    // ---------- Estructuras de Grafo ----------
    struct Node {
        QString id;
        QString route;
        bool    locked = false;

        // Visual
        QGraphicsPixmapItem* item = nullptr;
        QPointF logicalPos = QPointF(0,0);
        qreal   targetScale = 1.0;
    };

    struct Edge {
        int a = -1;
        int b = -1;
        QGraphicsLineItem* line = nullptr;
    };

    // Escena / fondo / input
    QPointer<GameScene> m_scene;
    Background*         m_bg = nullptr;
    QSet<int>           m_keys;
    QTimer              m_input;

    // Grafo
    std::vector<Node>   m_nodes;
    std::vector<Edge>   m_edges;
    QMap<QString,int>   m_indexById;
    int                 m_current = 0;

    // Helpers de construcción
    void buildGraph();
    int  addNode(const QString& id, const QString& route, bool locked, const QString& resPath,
                const QString& fallback, int targetHeight, const QPointF& logicalPos);
    void addEdge(const QString& aId, const QString& bId);

    // Layout / visual
    QPixmap loadPx(const QString& resPath, const QString& fallbackPath);
    void layoutAll();
    void layoutNodes();
    void layoutEdges();
    void updateSelectionVisuals();

    // Navegación
    void selectNextNeighbor(int dir);
    void travelToCurrent();

    // Utilidad de vecinos (desde aristas)
    QVector<int> neighborsOf(int nodeIndex) const;
    int m_prev = -1;

};
