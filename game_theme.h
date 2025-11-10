#pragma once
#include <QColor>
#include <QFont>
class QGraphicsTextItem;

namespace UiTheme {

void init();

QColor text();
QColor accent();
QColor accentGold();
QColor panelBg();
QColor panelStroke();

QFont fontSmall(bool bold=true);
QFont fontMedium(bool bold=true);
QFont fontLarge(bool bold=true);

void applyGlow(QGraphicsTextItem* item, QColor glow = QColor(0,229,255,160), qreal rad=18.0);

}
