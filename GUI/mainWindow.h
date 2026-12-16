#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QColor>
#include <QMainWindow>
#include <QSet>
#include <QString>
#include <QVector>
#include <QWidget>

#include <deque>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "BoardGame_Framework.h"

class QButtonGroup;
class QComboBox;
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

// >>> xo logic types (plain C++, no Qt)
namespace xo {

typedef std::vector<std::vector<int>> Grid;   // every cell as an int (chars are stored by code)

struct Seg {                                   // a straight line drawn from one cell to another
    int r1, c1, r2, c2;
    std::string key() const;
};

typedef std::function<std::vector<Seg>(const Grid &)> Detector;

enum class Choice { Human, Random, Smart };
enum class Input { Cell, Column, PieceMove, CellLetter, CellNumber };
enum class Look { Letters, Shapes, Discs };

struct SimpleMove { int r, c, fr, fc; };

// One running game (board + two players + engine) behind a type-neutral interface,
// so the GUI does not care whether a game uses char or int cells.
class Session {
public:
    virtual ~Session() = default;
    virtual bool submit(int r, int c, int value, int fromR, int fromC) = 0;
    virtual bool stepAI() = 0;
    virtual bgf::GameStatus status() const = 0;
    virtual int currentIndex() const = 0;
    virtual Grid grid(bool display) const = 0;
    virtual std::vector<SimpleMove> validMoves(int playerIndex) const = 0;
    virtual bgf::PlayerType playerType(int i) const = 0;
    virtual std::string playerName(int i) const = 0;
    virtual int playerSymbol(int i) const = 0;

    Detector detector;                         // finds the scoring / winning lines on a grid
};

} // namespace xo
// <<< xo logic types

namespace xo {

struct Theme {
    QColor cellA, cellB, panel, accent;
};

struct GameInfo {
    QString id, title, tagline, rules, glyph, p1Tag, p2Tag;
    int rows = 3, cols = 3;
    int blank = ' ';          // value that means "empty cell"
    int voidValue = -1;       // value that means "not part of the board" (-1 = none)
    Input input = Input::Cell;
    Look look = Look::Shapes;
    bool roundCells = false;
    bool numeric = false;
    bool memory = false;
    bool showScore = false;
    bool hasAI = false;
    bool canCallDraw = false;
    bool restoreRemoved = false;
    Theme theme;
    std::function<std::unique_ptr<Session>(const std::string &, Choice, const std::string &, Choice)> make;
};

const std::vector<GameInfo> &allGames();

} // namespace xo

struct LineView {
    xo::Seg seg;
    int owner;
};

// ---------------------------------------------------------------------------
// BoardWidget: paints any grid (pastel tiles, pieces, win lines) and reports clicks
// ---------------------------------------------------------------------------
class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget *parent = nullptr);

    void setGame(const xo::GameInfo *info);
    void setCells(const xo::Grid &shown, const xo::Grid &real,
                  const std::vector<std::vector<int>> &owners);
    void setLines(const std::vector<LineView> &lines);
    void setInteractive(bool on);
    void setActivePlayer(int idx);
    void setHints(const QSet<int> &targets, int selR, int selC);
    void setFaded(int r, int c);

    QSize sizeHint() const override { return QSize(560, 520); }

signals:
    void cellClicked(int row, int col);
    void keyTyped(int code);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void metrics(double &x0, double &y0, double &cell) const;
    bool cellAt(const QPoint &pt, int &r, int &c) const;
    bool filled(int v) const;
    bool isVoid(int r, int c) const;
    bool isHot(int r, int c) const;
    void drawPiece(QPainter &p, const QPointF &center, double cell, int value, int owner, bool hidden) const;

    const xo::GameInfo *info_ = nullptr;
    xo::Grid shown_, real_;
    std::vector<std::vector<int>> owner_;
    std::vector<LineView> lines_;
    QSet<int> hints_;
    bool interactive_ = false;
    int activeOwner_ = 0;
    int hoverR_ = -1, hoverC_ = -1;
    int selR_ = -1, selC_ = -1;
    int fadeR_ = -1, fadeC_ = -1;
};

// ---------------------------------------------------------------------------
// MainWindow: menu -> player setup -> game
// ---------------------------------------------------------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void buildMenuPage();
    void buildSetupPage();
    void buildGamePage();
    QPushButton *makeCard(const xo::GameInfo &g, int index);

    void showMenu();
    void showSetup(int index, bool keepChoices);
    void updatePlaceholders();
    void startFromSetup();
    void startGame();

    void onCellClicked(int r, int c);
    bool tryMove(int r, int c, int value, int fromR = -1, int fromC = -1);
    void afterMove(const xo::Grid &before, int mover);
    void beginTurn();
    void scheduleAI();
    void runAI();
    void refreshBoard();
    void updateChips();
    void buildPalette();
    void updatePalette();
    void handleKeyInput(int key);
    void setStatus(const QString &text);
    QString turnText(int idx) const;
    int scoreOf(int owner) const;

    void finishGame();
    void showResultDialog();
    void callDraw();

    // pages
    QStackedWidget *pages_ = nullptr;
    QWidget *menuPage_ = nullptr;
    QWidget *setupPage_ = nullptr;
    QWidget *gamePage_ = nullptr;

    // setup page
    QLabel *setupTitle_ = nullptr;
    QLabel *setupRules_ = nullptr;
    QLabel *setupHead_[2] = { nullptr, nullptr };
    QFrame *setupCard_[2] = { nullptr, nullptr };
    QLineEdit *nameEdit_[2] = { nullptr, nullptr };
    QComboBox *typeCombo_[2] = { nullptr, nullptr };
    QPushButton *startBtn_ = nullptr;

    // game page
    QLabel *gameTitle_ = nullptr;
    QLabel *chip_[2] = { nullptr, nullptr };
    QLabel *status_ = nullptr;
    BoardWidget *board_ = nullptr;
    QWidget *paletteBox_ = nullptr;
    QWidget *paletteHolder_ = nullptr;
    QGridLayout *paletteLayout_ = nullptr;
    QButtonGroup *paletteGroup_ = nullptr;
    QVector<QPushButton *> keys_;
    QPushButton *drawBtn_ = nullptr;

    // game state
    int gameIndex_ = -1;
    const xo::GameInfo *game_ = nullptr;
    std::unique_ptr<xo::Session> session_;
    QString names_[2];
    xo::Choice choices_[2] = { xo::Choice::Human, xo::Choice::Random };
    std::vector<std::vector<int>> owners_;
    std::vector<LineView> lines_;
    std::set<std::string> known_;
    std::deque<std::pair<int, int>> order_;   // Infinity: placement order of the pieces on the board
    int selR_ = -1, selC_ = -1;               // 4x4: selected piece
    int pickValue_ = 0;                       // Word: chosen letter, Numerical: chosen number
    bool gameOver_ = true;
    bool forcedDraw_ = false;
    int token_ = 0;                           // invalidates timers that belong to an old game
};

#endif // MAINWINDOW_H