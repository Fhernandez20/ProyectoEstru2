#include "door.h"
#include <QPixmap>

void Door::highlight(bool open)
{
    if (open == m_open)
        return;

    m_open = open;

    if (open) {
        setPixmap(QPixmap(":/door_open.png"));
    } else {
        setPixmap(QPixmap(":/door.png"));
    }
}
