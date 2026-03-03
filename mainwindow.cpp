#include "mainwindow.h"

#include <QApplication>
#include <QComboBox>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStatusBar>
#include <QString>
#include <QVBoxLayout>

namespace {
QString bestTimeText(qint64 value)
{
    return (value < 0) ? QStringLiteral("--") : QString::number(value) + QStringLiteral(" ms");
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Reaction Battle Arena");
    setMinimumSize(980, 620);
    setFocusPolicy(Qt::StrongFocus);

    _center = new QWidget(this);
    setCentralWidget(_center);

    auto *layout = new QVBoxLayout(_center);
    layout->setSpacing(12);
    layout->setContentsMargins(26, 26, 26, 26);

    _title = new QLabel("REACTION BATTLE", _center);
    _title->setObjectName("titleLabel");

    _subtitle = new QLabel("", _center);
    _subtitle->setObjectName("subtitleLabel");
    _subtitle->hide();

    auto *setupRow = new QHBoxLayout();
    setupRow->setSpacing(8);
    _nameP1 = new QLineEdit(_center);
    _nameP1->setPlaceholderText("Player 1 name");
    _nameP1->setText("P1");

    _nameP2 = new QLineEdit(_center);
    _nameP2->setPlaceholderText("Player 2 name");
    _nameP2->setText("P2");

    _cmbDifficulty = new QComboBox(_center);
    _cmbDifficulty->addItem("Easy");
    _cmbDifficulty->addItem("Normal");
    _cmbDifficulty->addItem("Hard");
    _cmbDifficulty->setCurrentIndex(1);

    setupRow->addWidget(_nameP1);
    setupRow->addWidget(_nameP2);
    setupRow->addWidget(_cmbDifficulty);

    _status = new QLabel(_center);
    _status->setObjectName("statusLabel");
    _status->setMinimumHeight(122);
    _status->setWordWrap(true);

    _score = new QLabel(_center);
    _score->setObjectName("cardLabel");

    _stats = new QLabel(_center);
    _stats->setObjectName("cardLabel");
    _stats->setWordWrap(true);

    _matchInfo = new QLabel(_center);
    _matchInfo->setObjectName("matchInfoLabel");

    _history = new QLabel(_center);
    _history->setObjectName("cardLabel");
    _history->setWordWrap(true);
    _history->setMinimumHeight(90);

    _roundPopup = new QLabel(_center);
    _roundPopup->setObjectName("roundPopup");
    _roundPopup->setAlignment(Qt::AlignCenter);
    _roundPopup->setVisible(false);
    _roundPopup->setAttribute(Qt::WA_TransparentForMouseEvents);

    _popupEffect = new QGraphicsOpacityEffect(_roundPopup);
    _popupEffect->setOpacity(0.0);
    _roundPopup->setGraphicsEffect(_popupEffect);

    _popupAnim = new QPropertyAnimation(_popupEffect, "opacity", this);
    _popupAnim->setDuration(900);
    _popupAnim->setKeyValueAt(0.0, 0.0);
    _popupAnim->setKeyValueAt(0.25, 1.0);
    _popupAnim->setKeyValueAt(1.0, 0.0);
    connect(_popupAnim, &QPropertyAnimation::finished, _roundPopup, &QLabel::hide);

    auto *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(10);

    _btnStart = new QPushButton("Raund Baslat (R)", _center);
    _btnReset = new QPushButton("Maci Sifirla (Esc)", _center);
    _cmbMatchMode = new QComboBox(_center);
    _cmbMatchMode->addItem("Serbest Mod");
    _cmbMatchMode->addItem("Best of 3");
    _cmbMatchMode->addItem("Best of 5");
    _cmbMatchMode->addItem("Best of 9");

    buttonRow->addWidget(_btnStart);
    buttonRow->addWidget(_btnReset);
    buttonRow->addWidget(_cmbMatchMode);
    buttonRow->addStretch();

    layout->addWidget(_title);
    layout->addWidget(_subtitle);
    layout->addLayout(setupRow);
    layout->addWidget(_status);
    layout->addWidget(_score);
    layout->addWidget(_stats);
    layout->addWidget(_matchInfo);
    layout->addWidget(_history);
    layout->addStretch();
    layout->addLayout(buttonRow);

    connect(_btnStart, &QPushButton::clicked, this, &MainWindow::startRound);
    connect(_btnReset, &QPushButton::clicked, this, &MainWindow::resetMatch);
    connect(_cmbMatchMode,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::onMatchModeChanged);
    connect(_cmbDifficulty,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::onDifficultyChanged);

    _randTimer.setSingleShot(true);
    connect(&_randTimer, &QTimer::timeout, this, &MainWindow::armGoSignal);

    _countdownTimer.setInterval(_countdownIntervalMs);
    connect(&_countdownTimer, &QTimer::timeout, this, &MainWindow::onCountdownTick);

    statusBar()->setSizeGripEnabled(false);
    onDifficultyChanged(_cmbDifficulty->currentIndex());
    resetUi();
    setState(State::Idle);
}

void MainWindow::setState(State s)
{
    _state = s;

    switch (_state) {
    case State::Idle:
        _btnStart->setEnabled(true);
        lockMatchControls(false);
        break;
    case State::Countdown:
    case State::WaitingRandom:
    case State::Go:
        _btnStart->setEnabled(false);
        lockMatchControls(true);
        break;
    case State::RoundOver:
        _btnStart->setEnabled(true);
        lockMatchControls(false);
        break;
    case State::MatchOver:
        _btnStart->setEnabled(false);
        lockMatchControls(false);
        break;
    }

    applyVisualTheme(_state);
}

void MainWindow::resetUi()
{
    _historyEntries.clear();
    appendHistory("Yeni mac hazirlandi");
    updateStatsLabel();
    setStatusMessage("Baslamaya hazir", "R ile baslat. A ve L tuslari ile yarisa basla.");
    updateStatusBarText("Hazir");
}

void MainWindow::updateStatsLabel()
{
    _score->setText(QString("Puan  |  %1: %2   %3: %4   |   Galibiyet  %1:%5  %3:%6   |   Raund:%7")
                        .arg(playerName(1))
                        .arg(_pointsP1)
                        .arg(playerName(2))
                        .arg(_pointsP2)
                        .arg(_winsP1)
                        .arg(_winsP2)
                        .arg(_roundCount));

    _stats->setText(
        QString("Streak  %1:%2  %3:%4   |   Erken basma  %1:%5  %3:%6\nEn iyi sure  %1:%7  %3:%8")
            .arg(playerName(1))
            .arg(_streakP1)
            .arg(playerName(2))
            .arg(_streakP2)
            .arg(_falseStartP1)
            .arg(_falseStartP2)
            .arg(bestTimeText(_bestMsP1))
            .arg(bestTimeText(_bestMsP2)));

    if (hasMatchWinner()) {
        const int winner = (_winsP1 > _winsP2) ? 1 : 2;
        _matchInfo->setText(
            QString("Mac tamamlandi -> Kazanan %1 (%2)").arg(playerName(winner)).arg(matchModeText()));
    } else {
        _matchInfo->setText(QString("Mod: %1   |   Zorluk: %2   |   Ozel raund puani x2")
                                .arg(matchModeText())
                                .arg(_cmbDifficulty->currentText()));
    }
}

void MainWindow::updateStatusBarText(const QString &message)
{
    statusBar()->showMessage(message);
}

void MainWindow::updateBestTime(int player, qint64 reactionMs)
{
    if (player == 1 && (_bestMsP1 < 0 || reactionMs < _bestMsP1)) {
        _bestMsP1 = reactionMs;
    } else if (player == 2 && (_bestMsP2 < 0 || reactionMs < _bestMsP2)) {
        _bestMsP2 = reactionMs;
    }
}

void MainWindow::applyVisualTheme(State state)
{
    QString background;
    QString statusBg;
    QString accent;

    switch (state) {
    case State::Idle:
        background = "qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #ffd9ee, stop:1 #ffc5e2)";
        statusBg = "#ffe7f4";
        accent = "#db2777";
        break;
    case State::Countdown:
        background = "qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #ffd3ea, stop:1 #ffbadf)";
        statusBg = "#ffe3f2";
        accent = "#be185d";
        break;
    case State::WaitingRandom:
        background = "qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #ffcee8, stop:1 #ffacd8)";
        statusBg = "#ffdff0";
        accent = "#9d174d";
        break;
    case State::Go:
        background = "qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #86efac, stop:1 #4ade80)";
        statusBg = "#dcfce7";
        accent = "#166534";
        break;
    case State::RoundOver:
    case State::MatchOver:
        background = "qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #ffddef, stop:1 #ffc8e3)";
        statusBg = "#ffeaf5";
        accent = "#701a75";
        break;
    }

    _center->setStyleSheet(QString(
                               "QWidget { background:%1; color:#4a044e; font-family:'Segoe UI'; }"
                               "QLabel#titleLabel { font-size:36px; font-weight:900; letter-spacing:1px; color:%3; }"
                               "QLabel#statusLabel {"
                               "  background:%2; border:1px solid rgba(131,24,67,0.18); border-radius:14px;"
                               "  padding:15px;"
                               "}"
                               "QLabel#cardLabel {"
                               "  background:rgba(255,255,255,0.54); border:1px solid rgba(131,24,67,0.16);"
                               "  border-radius:12px; padding:12px; font-size:15px;"
                               "}"
                               "QLabel#matchInfoLabel { color:%3; font-size:15px; font-weight:800; }"
                               "QPushButton, QComboBox, QLineEdit {"
                               "  color:#4a044e; background:#ffe9f5; border:1px solid #f9a8d4;"
                               "  border-radius:10px; padding:9px 14px; font-size:14px; font-weight:700;"
                               "}"
                               "QPushButton:hover { background:#ffd9ed; border-color:%3; }"
                               "QPushButton:disabled { background:#fbcfe8; color:#9d174d; }")
                               .arg(background)
                               .arg(statusBg)
                               .arg(accent));
}

void MainWindow::setStatusMessage(const QString &title, const QString &detail)
{
    _status->setText(QString("<div style='font-size:30px; font-weight:900; margin-bottom:6px;'>%1</div>"
                             "<div style='font-size:16px; color:#701a75;'>%2</div>")
                         .arg(title)
                         .arg(detail));
}

void MainWindow::lockMatchControls(bool locked)
{
    _cmbMatchMode->setEnabled(!locked);
    _cmbDifficulty->setEnabled(!locked);
    _nameP1->setEnabled(!locked);
    _nameP2->setEnabled(!locked);
}

bool MainWindow::hasMatchWinner() const
{
    const int needed = requiredWins();
    return needed > 0 && (_winsP1 >= needed || _winsP2 >= needed);
}

int MainWindow::requiredWins() const
{
    switch (_cmbMatchMode->currentIndex()) {
    case 1:
        return 2;
    case 2:
        return 3;
    case 3:
        return 5;
    default:
        return 0;
    }
}

QString MainWindow::matchModeText() const
{
    return _cmbMatchMode->currentText();
}

QString MainWindow::playerName(int player) const
{
    const QString fallback = (player == 1) ? QStringLiteral("P1") : QStringLiteral("P2");
    const QString name = (player == 1) ? _nameP1->text().trimmed() : _nameP2->text().trimmed();
    return name.isEmpty() ? fallback : name;
}

int MainWindow::roundPointValue(int winner) const
{
    const int streak = (winner == 1) ? _streakP1 : _streakP2;
    const int base = 10;
    const int streakBonus = streak * 2;
    int difficultyBonus = 0;
    if (_cmbDifficulty->currentIndex() == 1)
        difficultyBonus = 2;
    if (_cmbDifficulty->currentIndex() == 2)
        difficultyBonus = 4;

    const int total = base + streakBonus + difficultyBonus;
    return _doublePointsRound ? total * 2 : total;
}

void MainWindow::appendHistory(const QString &entry)
{
    _historyEntries.prepend(entry);
    while (_historyEntries.size() > 6) {
        _historyEntries.removeLast();
    }

    QString text = QStringLiteral("Son olaylar:\n");
    for (const QString &item : _historyEntries) {
        text += QStringLiteral("- ") + item + QStringLiteral("\n");
    }
    _history->setText(text.trimmed());
}

void MainWindow::onMatchModeChanged(int)
{
    resetMatch();
    updateStatusBarText("Mod degisti, mac sifirlandi");
}

void MainWindow::onDifficultyChanged(int index)
{
    if (index == 0) {
        _countdownIntervalMs = 760;
        _waitMinMs = 950;
        _waitMaxMs = 2700;
        _specialChancePercent = 20;
    } else if (index == 1) {
        _countdownIntervalMs = 700;
        _waitMinMs = 700;
        _waitMaxMs = 2200;
        _specialChancePercent = 25;
    } else {
        _countdownIntervalMs = 620;
        _waitMinMs = 480;
        _waitMaxMs = 1500;
        _specialChancePercent = 30;
    }

    _countdownTimer.setInterval(_countdownIntervalMs);
    if (_state == State::Idle || _state == State::RoundOver) {
        updateStatsLabel();
        appendHistory(QString("Zorluk secildi: %1").arg(_cmbDifficulty->currentText()));
    }
}

void MainWindow::startRound()
{
    if (hasMatchWinner()) {
        setState(State::MatchOver);
        setStatusMessage("Mac tamamlandi", "Yeni mac icin Reset kullan.");
        updateStatusBarText("Mac tamamlandi");
        return;
    }

    _doublePointsRound = (QRandomGenerator::global()->bounded(100) < _specialChancePercent);
    _countdownValue = 3;
    setState(State::Countdown);

    if (_doublePointsRound) {
        setStatusMessage("Ozel Raund", "Bu raund puan x2. 3 saniye sonra basliyor.");
        showRoundPopup("X2 BONUS ROUND", "#be185d");
    } else {
        setStatusMessage("Hazir ol", "3 saniyelik geri sayim basladi.");
    }

    playCountdownSound();
    appendHistory(QString("Yeni raund acildi (%1)").arg(_cmbDifficulty->currentText()));
    updateStatusBarText("Geri sayim basladi");
    _countdownTimer.start();
    setFocus();
}

void MainWindow::onCountdownTick()
{
    if (_countdownValue > 1) {
        _countdownValue--;
        setStatusMessage(QString::number(_countdownValue), "Bekle... sinyal birazdan gelecek");
        playCountdownSound();
        return;
    }

    _countdownTimer.stop();
    setState(State::WaitingRandom);
    setStatusMessage("Bekle", "Yesil sinyal gelmeden basma");
    updateStatusBarText("Sinyal bekleniyor");

    const int randomMs = QRandomGenerator::global()->bounded(_waitMinMs, _waitMaxMs + 1);
    _randTimer.start(randomMs);
}

void MainWindow::armGoSignal()
{
    setState(State::Go);
    setStatusMessage("YESIL! SIMDI", "A veya L - en hizli oyuncu puani alir");
    showRoundPopup("GO!", "#166534");
    playGoSound();
    updateStatusBarText("YESIL sinyal verildi");
    _goTimer.restart();
}

void MainWindow::resetMatch()
{
    _randTimer.stop();
    _countdownTimer.stop();
    _countdownValue = 3;
    _doublePointsRound = false;

    _roundCount = 0;
    _pointsP1 = 0;
    _pointsP2 = 0;
    _winsP1 = 0;
    _winsP2 = 0;
    _streakP1 = 0;
    _streakP2 = 0;
    _falseStartP1 = 0;
    _falseStartP2 = 0;
    _bestMsP1 = -1;
    _bestMsP2 = -1;

    setState(State::Idle);
    resetUi();
    appendHistory(QString("Mac sifirlandi (%1 vs %2)").arg(playerName(1)).arg(playerName(2)));
    updateStatusBarText("Mac sifirlandi");
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    if (event->key() == KEY_START) {
        if (_state == State::Idle || _state == State::RoundOver) {
            startRound();
        }
        return;
    }

    if (event->key() == KEY_RESET) {
        resetMatch();
        return;
    }

    if (event->key() == KEY_P1) {
        registerPress(1);
        return;
    }

    if (event->key() == KEY_P2) {
        registerPress(2);
        return;
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::registerPress(int player)
{
    if (_state == State::Idle || _state == State::RoundOver || _state == State::MatchOver
        || _state == State::Countdown) {
        return;
    }

    const int opponent = (player == 1) ? 2 : 1;

    if (_state == State::WaitingRandom) {
        _randTimer.stop();
        _roundCount++;

        if (player == 1) {
            _falseStartP1++;
            _winsP2++;
            _streakP1 = 0;
            _streakP2++;
            _pointsP2 += roundPointValue(2);
        } else {
            _falseStartP2++;
            _winsP1++;
            _streakP2 = 0;
            _streakP1++;
            _pointsP1 += roundPointValue(1);
        }

        appendHistory(
            QString("Erken basma: %1 -> raund %2").arg(playerName(player)).arg(playerName(opponent)));

        if (hasMatchWinner()) {
            const int winner = (_winsP1 > _winsP2) ? 1 : 2;
            setState(State::MatchOver);
            setStatusMessage("Erken basma",
                             QString("%1 erken basti. Maci %2 kazandi.")
                                 .arg(playerName(player))
                                 .arg(playerName(winner)));
            appendHistory(QString("Mac bitti -> Kazanan %1").arg(playerName(winner)));
            showRoundPopup(QString("%1 WINS MATCH").arg(playerName(winner).toUpper()), "#701a75");
            playWinSound();
            updateStatusBarText("Mac tamamlandi");
        } else {
            setState(State::RoundOver);
            setStatusMessage("Erken basma",
                             QString("%1 erken basti. Raund %2'ye gitti.")
                                 .arg(playerName(player))
                                 .arg(playerName(opponent)));
            showRoundPopup("FALSE START", "#9d174d");
            playFalseStartSound();
            updateStatusBarText("Erken basma tespit edildi");
        }

        updateStatsLabel();
        return;
    }

    if (_state == State::Go) {
        const qint64 reactionMs = _goTimer.elapsed();
        _roundCount++;

        const int points = roundPointValue(player);
        if (player == 1) {
            _winsP1++;
            _streakP1++;
            _streakP2 = 0;
            _pointsP1 += points;
        } else {
            _winsP2++;
            _streakP2++;
            _streakP1 = 0;
            _pointsP2 += points;
        }

        updateBestTime(player, reactionMs);
        const QString bonusText = _doublePointsRound ? " (x2 ozel raund)" : "";
        appendHistory(QString("Raund: %1 kazandi (%2 ms, +%3)").arg(playerName(player)).arg(reactionMs).arg(points));

        if (hasMatchWinner()) {
            setState(State::MatchOver);
            setStatusMessage("Mac tamamlandi",
                             QString("Kazanan %1 - %2 ms - +%3 puan%4")
                                 .arg(playerName(player))
                                 .arg(reactionMs)
                                 .arg(points)
                                 .arg(bonusText));
            appendHistory(QString("Mac bitti -> Kazanan %1").arg(playerName(player)));
            showRoundPopup(QString("%1 CHAMPION").arg(playerName(player).toUpper()), "#701a75");
            playWinSound();
            updateStatusBarText("Mac tamamlandi");
        } else {
            setState(State::RoundOver);
            setStatusMessage("Raund bitti",
                             QString("%1 kazandi - %2 ms - +%3 puan%4")
                                 .arg(playerName(player))
                                 .arg(reactionMs)
                                 .arg(points)
                                 .arg(bonusText));
            showRoundPopup(QString("%1 +%2").arg(playerName(player)).arg(points), "#be185d");
            playWinSound();
            updateStatusBarText(QString("Raund %1 ms'de bitti").arg(reactionMs));
        }

        updateStatsLabel();
    }
}

void MainWindow::showRoundPopup(const QString &text, const QString &accentColor)
{
    _roundPopup->setStyleSheet(QString("QLabel#roundPopup {"
                                       "background:rgba(255, 245, 252, 0.92);"
                                       "color:%1;"
                                       "border:2px solid %1;"
                                       "border-radius:14px;"
                                       "font-size:28px;"
                                       "font-weight:900;"
                                       "padding:12px 18px;"
                                       "}")
                             .arg(accentColor));

    _roundPopup->setText(text);
    _roundPopup->adjustSize();

    const int popupW = qMin(_center->width() - 40, qMax(300, _roundPopup->width() + 40));
    const int popupH = 88;
    _roundPopup->setFixedSize(popupW, popupH);
    _roundPopup->move((_center->width() - popupW) / 2, (_center->height() - popupH) / 2);
    _roundPopup->raise();
    _roundPopup->show();

    _popupAnim->stop();
    _popupAnim->start();
}

void MainWindow::playCountdownSound()
{
    QApplication::beep();
}

void MainWindow::playGoSound()
{
    QApplication::beep();
    QTimer::singleShot(80, this, [] { QApplication::beep(); });
}

void MainWindow::playWinSound()
{
    QApplication::beep();
    QTimer::singleShot(90, this, [] { QApplication::beep(); });
    QTimer::singleShot(180, this, [] { QApplication::beep(); });
}

void MainWindow::playFalseStartSound()
{
    QApplication::beep();
    QTimer::singleShot(200, this, [] { QApplication::beep(); });
}
