#pragma once

#include <QElapsedTimer>
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtGlobal>

class QLabel;
class QPushButton;
class QComboBox;
class QLineEdit;
class QKeyEvent;
class QGraphicsOpacityEffect;
class QPropertyAnimation;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void startRound();
    void onCountdownTick();
    void armGoSignal();
    void resetMatch();
    void onMatchModeChanged(int index);
    void onDifficultyChanged(int index);

private:
    enum class State { Idle, Countdown, WaitingRandom, Go, RoundOver, MatchOver };

    void setState(State s);
    void resetUi();
    void updateStatsLabel();
    void updateStatusBarText(const QString &message);
    void updateBestTime(int player, qint64 reactionMs);
    void applyVisualTheme(State state);
    void setStatusMessage(const QString &title, const QString &detail);
    void lockMatchControls(bool locked);
    bool hasMatchWinner() const;
    int requiredWins() const;
    QString matchModeText() const;
    QString playerName(int player) const;
    int roundPointValue(int winner) const;
    void appendHistory(const QString &entry);
    void showRoundPopup(const QString &text, const QString &accentColor);
    void playCountdownSound();
    void playGoSound();
    void playWinSound();
    void playFalseStartSound();
    void registerPress(int player);

    State _state = State::Idle;

    QWidget *_center = nullptr;
    QLabel *_title = nullptr;
    QLabel *_subtitle = nullptr;
    QLabel *_status = nullptr;
    QLabel *_score = nullptr;
    QLabel *_stats = nullptr;
    QLabel *_matchInfo = nullptr;
    QLabel *_history = nullptr;
    QLabel *_roundPopup = nullptr;
    QPushButton *_btnStart = nullptr;
    QPushButton *_btnReset = nullptr;
    QComboBox *_cmbMatchMode = nullptr;
    QComboBox *_cmbDifficulty = nullptr;
    QLineEdit *_nameP1 = nullptr;
    QLineEdit *_nameP2 = nullptr;

    QTimer _randTimer;
    QTimer _countdownTimer;
    QElapsedTimer _goTimer;
    QGraphicsOpacityEffect *_popupEffect = nullptr;
    QPropertyAnimation *_popupAnim = nullptr;

    int _countdownValue = 3;
    int _countdownIntervalMs = 700;
    int _waitMinMs = 700;
    int _waitMaxMs = 2200;
    int _specialChancePercent = 25;
    bool _doublePointsRound = false;

    QStringList _historyEntries;

    int _roundCount = 0;
    int _pointsP1 = 0;
    int _pointsP2 = 0;
    int _winsP1 = 0;
    int _winsP2 = 0;
    int _streakP1 = 0;
    int _streakP2 = 0;
    int _falseStartP1 = 0;
    int _falseStartP2 = 0;
    qint64 _bestMsP1 = -1;
    qint64 _bestMsP2 = -1;

    const int KEY_P1 = Qt::Key_A;
    const int KEY_P2 = Qt::Key_L;
    const int KEY_START = Qt::Key_R;
    const int KEY_RESET = Qt::Key_Escape;
};
