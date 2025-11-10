#include "gamescene.h"
#include "game_theme.h"

GameScene::GameScene(QObject* parent)
    : QGraphicsScene(parent)
{
    setSceneRect(0,0,800,600);
    m_timer.setInterval(16); // ~60 FPS
    m_timer.start();
}
void GameScene::showHintText(const QString& text, const QPointF& pos)
{
    if (!m_hintText) {
        m_hintText = addText("", UiTheme::fontSmall(true));
        m_hintText->setDefaultTextColor(UiTheme::text());
        m_hintText->setZValue(100);
        UiTheme::applyGlow(m_hintText);
    }

    m_hintText->setFont(UiTheme::fontSmall(true));
    m_hintText->setDefaultTextColor(UiTheme::text());
    m_hintText->setPlainText(text);

    const QRectF bounds = m_hintText->boundingRect();
    const QPointF centeredPos(pos.x() - bounds.width() / 2.0,
                              pos.y() - bounds.height() / 2.0);
    m_hintText->setPos(centeredPos);
    m_hintText->show();
}



void GameScene::hideHintText()
{
    if (m_hintText)
        m_hintText->hide();
}
