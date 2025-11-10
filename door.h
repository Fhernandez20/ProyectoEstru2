#pragma once
#include <QObject>
#include <QGraphicsPixmapItem>
#include <QLineF>

class Door : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    void highlight(bool open);
    bool isOpen() const { return m_open; }

    explicit Door(int id, const QPixmap& px, QGraphicsItem* parent=nullptr)
        : QGraphicsPixmapItem(parent), m_id(id)
    {
        setPixmap(px);
        setOffset(-px.width()/2.0, -px.height()/2.0);
        setZValue(1);
        setTransformationMode(Qt::FastTransformation);
    }

    int id() const { return m_id; }

    void setInteractRadius(double r) { m_radius = r; }
    bool canInteractWith(QGraphicsItem* other) const {
        if (!other) return false;
        return QLineF(scenePos(), other->scenePos()).length() <= m_radius;
    }

private:
    int m_id = 0;
    double m_radius = 80.0;
    bool m_open = false;

};
