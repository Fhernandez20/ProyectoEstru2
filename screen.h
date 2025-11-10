#pragma once
#include <QObject>

class GameScene;
class GameView;

class Screen : public QObject {
    Q_OBJECT
public:
    explicit Screen(QObject* parent=nullptr) : QObject(parent) {}
    ~Screen() override = default;

    virtual GameScene* scene() const = 0;
    virtual void onEnter(GameView* view) = 0;
    virtual void onExit() = 0;

    virtual void onKeyPress(int key)   { Q_UNUSED(key); }
    virtual void onKeyRelease(int key) { Q_UNUSED(key); }

    virtual void onResize(const QSize&) {}
signals:
    void requestScreenChange(const QString& screenName);
    void requestAddLife(int delta);
    void requestUnlockPlanet(const QString& planet);

};
