// mainwindow.h
#pragma once
#include <QMainWindow>
#include <memory>
#include <QSet>

class GameView;
class Screen;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    int totalCorrectRun() const { return m_totalCorrectRun; }
    int m_totalCorrectRun = 0;
    int m_lives = 0;
    int maxLives() const { return kMaxLives; }
    int unlockedPlanetsCount() const { return m_unlockedPlanets.size(); }
    bool hasUnlocked(const QString& planet) const { return m_unlockedPlanets.contains(planet); }


protected:
    void keyPressEvent(QKeyEvent*) override;
    void keyReleaseEvent(QKeyEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void showEvent(QShowEvent*) override;

private:
    Ui::MainWindow *ui = nullptr;
    GameView* view = nullptr;
    bool m_lastWasMini = false;
    int  m_livesBeforeMini = 0;

    QString m_pendingPlanetUnlock;
    std::unique_ptr<Screen> currentScreen;

    bool m_teamChosen = false;
    bool m_teamRationalist = false;
    int kMaxLives = 4;
    bool m_enteredBaseL4 = false;

    void switchTo(std::unique_ptr<Screen> next);
    void connectScreenSignals(Screen* s);
    QSet<QString> m_unlockedPlanets;

private slots:
    void switchToByName(const QString& name);
    void onAddLife(int delta);

    void onMiniQuizFinished(int correctInMini);
};
