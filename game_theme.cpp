#include "game_theme.h"
#include <QFontDatabase>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsTextItem>

namespace {
QString g_family = "Arial";
}

void UiTheme::init() {
    QStringList candidates = {
        "Consolas",
        "DejaVu Sans Mono",
        "Menlo",
        "Monospace"
    };

    for (const QString& fam : candidates) {
        if (QFontDatabase::hasFamily(fam)) {
            g_family = fam;
            return;
        }
    }

    // fallback final
    g_family = "Arial";
}


QColor UiTheme::text()        { return QColor("#E6F1FF"); }
QColor UiTheme::accent()      { return QColor("#00E5FF"); }
QColor UiTheme::accentGold()  { return QColor("#FFD700"); }
QColor UiTheme::panelBg()     { return QColor(0,0,0,160); }
QColor UiTheme::panelStroke() { return QColor(255,255,255,200); }

static QFont makeFont(int px, bool bold) {
    QFont f(g_family, /*pointSize*/ 10);
    f.setPixelSize(px);
    f.setBold(bold);
    f.setKerning(true);
    f.setStyleStrategy(QFont::PreferAntialias);
    // Un poco de tracking para look sci-fi
    f.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
    return f;
}

QFont UiTheme::fontSmall (bool bold) { return makeFont(12, bold); }
QFont UiTheme::fontMedium(bool bold) { return makeFont(14, bold); }
QFont UiTheme::fontLarge (bool bold) { return makeFont(18, bold); }

void UiTheme::applyGlow(QGraphicsTextItem* item, QColor glow, qreal rad) {
    if (!item) return;
    auto* fx = new QGraphicsDropShadowEffect(item);
    fx->setBlurRadius(rad);
    fx->setColor(glow);
    fx->setOffset(0,0);
    item->setGraphicsEffect(fx);
}


