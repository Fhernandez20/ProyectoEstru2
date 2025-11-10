#pragma once
#include "screen.h"

#include <QPointer>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QGraphicsProxyWidget>
#include <QLineEdit>
#include <QPushButton>

class MainWindow;
class GameScene;
class GameView;
class Background;

class ResultScreen : public Screen {
    Q_OBJECT
public:
    explicit ResultScreen(MainWindow* owner);
    ~ResultScreen() override = default;

    GameScene* scene() const override { return m_scene; }
    void onEnter(GameView* view) override;
    void onExit() override;
    void onResize(const QSize& viewSize) override;

private slots:
    void saveAndShowRanking();

private:
    MainWindow* m_owner = nullptr;

    QPointer<GameScene> m_scene;
    Background* m_bg = nullptr;
    bool m_committed = false;

    QGraphicsTextItem*   m_title = nullptr;
    QGraphicsTextItem*   m_savedMsg = nullptr;
    QGraphicsTextItem*   m_rankingText = nullptr;

    QGraphicsProxyWidget* m_nameProxy = nullptr;
    QGraphicsProxyWidget* m_btnProxy  = nullptr;
    QLineEdit*   m_nameEdit = nullptr;
    QPushButton* m_saveBtn  = nullptr;

    struct Entry { QString name; int score = 0; };
    QString rankingPath() const;
    static void loadRanking(const QString& path, QVector<Entry>& out);
    static void saveRanking(const QString& path, const QVector<Entry>& in);
    static int  partition(QVector<Entry>& a, int l, int r);
    static void quickSort(QVector<Entry>& a, int l, int r);
    static QString toFixedWidthTable(const QVector<Entry>& a, int maxRows = 15);
    void showRankingAtFormSpot();

    QGraphicsProxyWidget* m_achBtnProxy = nullptr;
    QPushButton*          m_achBtn      = nullptr;

    QGraphicsRectItem*    m_achPanel    = nullptr;
    QGraphicsTextItem*    m_achText     = nullptr;
    QGraphicsProxyWidget* m_achCloseProxy = nullptr;
    QPushButton*          m_achCloseBtn = nullptr;
    bool m_achOpen = false;
    void showAchievementsPopup();
    void hideAchievementsPopup();
    QString buildAchievementsText() const;
    void setRankingVisible(bool on);

    QPointF m_rankingFixedPos;
    QPointF m_savedMsgFixedPos;
    bool    m_rankingPinned = false;




};
