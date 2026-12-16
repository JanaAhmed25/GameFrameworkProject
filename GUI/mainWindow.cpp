#include "mainWindow.h"

#include "Diamond_Game.h"
#include "five_by_five.h"
#include "FourByFour_Game.h"
#include "FourInRow_Game.h"
#include "Infinity_Game.h"
#include "MemoryXO_Game.h"
#include "Misère_Game.h"
#include "NumericalBoard.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "word_tic_tac.h"

#include <QAbstractButton>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <unordered_set>

namespace {

// Distinct, warm, cohesive colors for Player 1 and Player 2 pieces & drawn lines
const QColor kP1Main("#D95D39");      // Warm Terracotta Coral
const QColor kP1Soft("#FDECE6");      // Soft Peach Tint
const QColor kP1Border("#E89B82");

const QColor kP2Main("#2A7B9B");      // Crisp Ocean Teal
const QColor kP2Soft("#E5F3F8");      // Soft Sky Tint
const QColor kP2Border("#82BDD4");

const QColor kNeutralPiece("#5B5377"); // Slate Plum (for shared letters/numbers)
const QColor kCanvasBg("#FBF9F5");     // Warm Alabaster Light Mode
const QColor kInkDark("#242933");

QString cssColor(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

void addSoftShadow(QWidget *w, int blur = 18, int dy = 4)
{
    auto *shadow = new QGraphicsDropShadowEffect(w);
    shadow->setBlurRadius(blur);
    shadow->setOffset(0, dy);
    shadow->setColor(QColor(36, 41, 51, 22));
    w->setGraphicsEffect(shadow);
}

// ---------------------------------------------------------------------------
// Generic typed adapter wrapping bgf::Board<T>, bgf::Player<T>, bgf::GameEngine<T>
// ---------------------------------------------------------------------------
template <typename T>
class TypedSession : public xo::Session {
public:
    TypedSession(std::shared_ptr<bgf::Board<T>> board,
                 std::array<std::shared_ptr<bgf::Player<T>>, 2> players,
                 xo::Detector det)
        : board_(std::move(board)),
        players_(std::move(players)),
        engine_(board_, players_, nullptr)
    {
        detector = std::move(det);
    }

    bool submit(int r, int c, int value, int fromR, int fromC) override
    {
        T sym = static_cast<T>(value);
        if (fromR >= 0 && fromC >= 0) {
            return engine_.submit_move(bgf::Move<T>(r, c, sym, fromR, fromC));
        }
        return engine_.submit_move(bgf::Move<T>(r, c, sym));
    }

    bool stepAI() override
    {
        return engine_.step_ai();
    }

    bgf::GameStatus status() const override
    {
        return engine_.get_status();
    }

    int currentIndex() const override
    {
        const bgf::Player<T> *cur = &engine_.get_current_player();
        return (cur == players_[0].get()) ? 0 : 1;
    }

    xo::Grid grid(bool display) const override
    {
        const auto &mat = display ? board_->get_display_matrix() : board_->get_board_matrix();
        xo::Grid out(mat.size());
        for (size_t i = 0; i < mat.size(); ++i) {
            out[i].resize(mat[i].size());
            for (size_t j = 0; j < mat[i].size(); ++j) {
                out[i][j] = static_cast<int>(mat[i][j]);
            }
        }
        return out;
    }

    std::vector<xo::SimpleMove> validMoves(int playerIndex) const override
    {
        std::vector<xo::SimpleMove> out;
        if (playerIndex < 0 || playerIndex > 1) return out;
        auto moves = board_->get_valid_moves(players_[playerIndex]->get_symbol());
        out.reserve(moves.size());
        for (const auto &m : moves) {
            out.push_back({
                m.get_x(),
                m.get_y(),
                m.get_from_x().value_or(-1),
                m.get_from_y().value_or(-1)
            });
        }
        return out;
    }

    bgf::PlayerType playerType(int i) const override
    {
        return players_[i]->get_type();
    }

    std::string playerName(int i) const override
    {
        return players_[i]->get_name();
    }

    int playerSymbol(int i) const override
    {
        return static_cast<int>(players_[i]->get_symbol());
    }

private:
    std::shared_ptr<bgf::Board<T>> board_;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
    bgf::GameEngine<T> engine_;
};

const std::unordered_set<std::string> &wordDict();

class GuiWordAIPlayer : public WordAIPlayer {
public:
    GuiWordAIPlayer(std::string name, char sym) : WordAIPlayer(std::move(name), sym) {}

    std::optional<bgf::Move<char>> choose_move() override
    {
        const auto *base = get_board_ptr();
        if (!base) return std::nullopt;
        const auto &mat = base->get_board_matrix();
        const auto &dict = wordDict();

        std::array<std::array<std::pair<int, int>, 3>, 8> lines = {{
            {{{0,0},{0,1},{0,2}}}, {{{1,0},{1,1},{1,2}}}, {{{2,0},{2,1},{2,2}}},
            {{{0,0},{1,0},{2,0}}}, {{{0,1},{1,1},{2,1}}}, {{{0,2},{1,2},{2,2}}},
            {{{0,0},{1,1},{2,2}}}, {{{0,2},{1,1},{2,0}}}
        }};

        auto scoreGrid = [&](const std::vector<std::vector<char>> &grid) {
            int score = 0;
            for (const auto &ln : lines) {
                char chs[3] = {
                    grid[ln[0].first][ln[0].second],
                    grid[ln[1].first][ln[1].second],
                    grid[ln[2].first][ln[2].second]
                };
                int empties = 0;
                for (char k : chs) if (k == ' ') ++empties;

                if (empties == 0) {
                    std::string w = {chs[0], chs[1], chs[2]};
                    if (dict.count(w)) score += 10000;
                } else {
                    int matches = 0;
                    for (const auto &w : dict) {
                        bool ok = true;
                        int m = 0;
                        for (int i = 0; i < 3; ++i) {
                            if (chs[i] != ' ') {
                                if (chs[i] == w[i]) ++m;
                                else { ok = false; break; }
                            }
                        }
                        if (ok && m > matches) matches = m;
                    }
                    score += matches * 15;
                }
            }
            return score;
        };

        std::vector<std::vector<char>> grid(3, std::vector<char>(3, ' '));
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                grid[r][c] = mat[r][c];

        int bestScore = -100000000;
        std::vector<bgf::Move<char>> bestMoves;

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (grid[r][c] != ' ') continue;
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    grid[r][c] = ch;
                    int s = scoreGrid(grid);
                    grid[r][c] = ' ';

                    if (s > bestScore) {
                        bestScore = s;
                        bestMoves.clear();
                        bestMoves.push_back(bgf::Move<char>(r, c, ch));
                    } else if (s == bestScore) {
                        bestMoves.push_back(bgf::Move<char>(r, c, ch));
                    }
                }
            }
        }

        if (bestMoves.empty()) return WordAIPlayer::choose_move();
        return bestMoves[std::rand() % static_cast<int>(bestMoves.size())];
    }
};

std::shared_ptr<bgf::Player<char>> makeCharPlayer(const std::string &name,
                                                  char sym,
                                                  xo::Choice choice,
                                                  const std::string &gameId)
{
    if (choice == xo::Choice::Smart) {
        if (gameId == "five") {
            return std::make_shared<FiveByFiveAIPlayer>(name, sym);
        }
        if (gameId == "word") {
            return std::make_shared<GuiWordAIPlayer>(name, sym);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    }
    if (choice == xo::Choice::Random) {
        return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    }
    return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

std::shared_ptr<bgf::Player<int>> makeIntPlayer(const std::string &name, int sym, xo::Choice choice)
{
    if (choice == xo::Choice::Random || choice == xo::Choice::Smart) {
        return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
    }
    return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
}

// ---------------------------------------------------------------------------
// Line detectors for all 11 games
// ---------------------------------------------------------------------------
std::vector<xo::Seg> detectNInARow(const xo::Grid &g, int len, int blank, int voidVal = -1)
{
    std::vector<xo::Seg> segs;
    int R = static_cast<int>(g.size());
    if (R == 0) return segs;
    int C = static_cast<int>(g[0].size());
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            int val = g[r][c];
            if (val == blank || val == voidVal) continue;
            for (int d = 0; d < 4; ++d) {
                int er = r + (len - 1) * dr[d];
                int ec = c + (len - 1) * dc[d];
                if (er < 0 || er >= R || ec < 0 || ec >= C) continue;
                bool ok = true;
                for (int k = 1; k < len; ++k) {
                    if (g[r + k * dr[d]][c + k * dc[d]] != val) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    segs.push_back({r, c, er, ec});
                }
            }
        }
    }
    return segs;
}

std::vector<xo::Seg> detectDiamond(const xo::Grid &g)
{
    std::vector<xo::Seg> out;
    int R = static_cast<int>(g.size());
    if (R == 0) return out;
    int C = static_cast<int>(g[0].size());
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    const char syms[2] = {'X', 'O'};

    for (char sym : syms) {
        std::vector<std::pair<int, xo::Seg>> fours;
        std::vector<std::pair<int, xo::Seg>> threes;

        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                if (g[r][c] != sym) continue;
                for (int d = 0; d < 4; ++d) {
                    int pr = r - dr[d], pc = c - dc[d];
                    if (pr >= 0 && pr < R && pc >= 0 && pc < C && g[pr][pc] == sym) continue;
                    int len = 0;
                    int nr = r, nc = c;
                    while (nr >= 0 && nr < R && nc >= 0 && nc < C && g[nr][nc] == sym) {
                        ++len;
                        nr += dr[d];
                        nc += dc[d];
                    }
                    if (len >= 4) {
                        fours.push_back({d, {r, c, r + (len - 1) * dr[d], c + (len - 1) * dc[d]}});
                    } else if (len == 3) {
                        threes.push_back({d, {r, c, r + 2 * dr[d], c + 2 * dc[d]}});
                    }
                }
            }
        }

        bool won = false;
        for (const auto &f : fours) {
            for (const auto &other : fours) {
                if (other.first != f.first) {
                    won = true;
                    break;
                }
            }
            for (const auto &t : threes) {
                if (t.first != f.first) {
                    won = true;
                    break;
                }
            }
        }
        if (won) {
            for (const auto &f : fours) out.push_back(f.second);
            for (const auto &t : threes) out.push_back(t.second);
        }
    }
    return out;
}

std::vector<xo::Seg> detectNumerical(const xo::Grid &g)
{
    std::vector<xo::Seg> out;
    if (g.size() < 3 || g[0].size() < 3) return out;

    auto check = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        int a = g[r1][c1], b = g[r2][c2], c = g[r3][c3];
        if (a != 0 && b != 0 && c != 0 && (a + b + c == 15)) {
            out.push_back({r1, c1, r3, c3});
        }
    };

    for (int i = 0; i < 3; ++i) {
        check(i, 0, i, 1, i, 2);
        check(0, i, 1, i, 2, i);
    }
    check(0, 0, 1, 1, 2, 2);
    check(0, 2, 1, 1, 2, 0);
    return out;
}

std::vector<xo::Seg> detectSUS(const xo::Grid &g)
{
    std::vector<xo::Seg> out;
    if (g.size() < 3 || g[0].size() < 3) return out;

    auto check = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        if (g[r1][c1] == 'S' && g[r2][c2] == 'U' && g[r3][c3] == 'S') {
            out.push_back({r1, c1, r3, c3});
        }
    };

    for (int i = 0; i < 3; ++i) {
        check(i, 0, i, 1, i, 2);
        check(0, i, 1, i, 2, i);
    }
    check(0, 0, 1, 1, 2, 2);
    check(0, 2, 1, 1, 2, 0);
    return out;
}

const std::unordered_set<std::string> &wordDict()
{
    static std::unordered_set<std::string> dict;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        auto loadFile = [&](const std::string &path) {
            std::ifstream in(path);
            if (!in.is_open()) return;
            std::string w;
            while (in >> w) {
                std::string clean;
                for (char ch : w) {
                    if (ch == '\r') continue;
                    if (ch >= 'a' && ch <= 'z') clean += char(ch - 'a' + 'A');
                    else if (ch >= 'A' && ch <= 'Z') clean += ch;
                }
                if (clean.size() == 3) dict.insert(clean);
            }
        };
        const char *paths[] = {
            "dic.txt",
            "../dic.txt",
            "../../dic.txt",
            "../../../dic.txt",
            "GUI/dic.txt",
            "../GUI/dic.txt"
        };
        for (const char *p : paths) {
            loadFile(p);
            if (!dict.empty()) break;
        }
    }
    return dict;
}

std::vector<xo::Seg> detectWord(const xo::Grid &g)
{
    std::vector<xo::Seg> out;
    if (g.size() < 3 || g[0].size() < 3) return out;
    const auto &dict = wordDict();

    auto check = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        int v1 = g[r1][c1], v2 = g[r2][c2], v3 = g[r3][c3];
        if (v1 <= 0 || v2 <= 0 || v3 <= 0) return;
        if (v1 == ' ' || v2 == ' ' || v3 == ' ') return;
        std::string w;
        w += static_cast<char>(std::toupper(static_cast<unsigned char>(v1)));
        w += static_cast<char>(std::toupper(static_cast<unsigned char>(v2)));
        w += static_cast<char>(std::toupper(static_cast<unsigned char>(v3)));
        if (dict.find(w) != dict.end()) {
            out.push_back({r1, c1, r3, c3});
        }
    };

    for (int i = 0; i < 3; ++i) {
        check(i, 0, i, 1, i, 2);
        check(0, i, 1, i, 2, i);
    }
    check(0, 0, 1, 1, 2, 2);
    check(0, 2, 1, 1, 2, 0);
    return out;
}

} // namespace

// ---------------------------------------------------------------------------
// xo::Seg & xo::allGames()
// ---------------------------------------------------------------------------
namespace xo {

std::string Seg::key() const
{
    int a1 = r1 * 100 + c1;
    int a2 = r2 * 100 + c2;
    if (a1 > a2) {
        return std::to_string(r2) + "," + std::to_string(c2) + "-" +
               std::to_string(r1) + "," + std::to_string(c1);
    }
    return std::to_string(r1) + "," + std::to_string(c1) + "-" +
           std::to_string(r2) + "," + std::to_string(c2);
}

const std::vector<GameInfo> &allGames()
{
    static const std::vector<GameInfo> games = []() {
        std::vector<GameInfo> list;

        // 1. SUS Game (Row 1, Col 1)
        {
            GameInfo g;
            g.id = "sus";
            g.title = "SUS";
            g.tagline = "Spell S-U-S across rows, columns & diagonals";
            g.rules = "Player 1 places S and Player 2 places U on a 3×3 grid. "
                      "Every time your move completes an S-U-S line, you score +1 point. "
                      "Most S-U-S lines after 9 moves wins!";
            g.glyph = "SUS";
            g.p1Tag = "S";
            g.p2Tag = "U";
            g.rows = 3;
            g.cols = 3;
            g.blank = ' ';
            g.input = Input::Cell;
            g.look = Look::Letters;
            g.showScore = true;
            g.theme = { QColor("#F3F7EC"), QColor("#E4EDD8"), QColor("#EFF5E7"), QColor("#5F8D4E") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<SUSBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'S', c1, "sus"),
                    makeCharPlayer(n2, 'U', c2, "sus")
                };
                return std::make_unique<TypedSession<char>>(b, p, detectSUS);
            };
            list.push_back(std::move(g));
        }

        // 2. Four-in-a-Row (Row 1, Col 2)
        {
            GameInfo g;
            g.id = "connect4";
            g.title = "Four-in-a-Row";
            g.tagline = "Drop discs into columns to connect four";
            g.rules = "Click any column on the 6×7 board to drop your disc to the lowest open slot. "
                      "First player to connect 4 discs horizontally, vertically, or diagonally wins.";
            g.glyph = "4×";
            g.p1Tag = "Coral Disc";
            g.p2Tag = "Teal Disc";
            g.rows = 6;
            g.cols = 7;
            g.blank = ' ';
            g.input = Input::Column;
            g.look = Look::Discs;
            g.roundCells = true;
            g.theme = { QColor("#EAF2FA"), QColor("#DCE8F5"), QColor("#E6EFF9"), QColor("#3B73B9") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<FourInRowBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "connect4"),
                    makeCharPlayer(n2, 'O', c2, "connect4")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 4, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 3. Numerical Tic-Tac-Toe (Row 1, Col 3)
        {
            GameInfo g;
            g.id = "numerical";
            g.title = "Numerical Tic-Tac-Toe";
            g.tagline = "Make any row, column, or diagonal sum to 15";
            g.rules = "Player 1 plays Odd numbers (1, 3, 5, 7, 9) and Player 2 plays Even numbers (2, 4, 6, 8). "
                      "Each number can be used once. Complete any line of three numbers adding up to 15 to win!";
            g.glyph = "15";
            g.p1Tag = "Odd (1–9)";
            g.p2Tag = "Even (2–8)";
            g.rows = 3;
            g.cols = 3;
            g.blank = 0;
            g.input = Input::CellNumber;
            g.look = Look::Letters;
            g.numeric = true;
            g.theme = { QColor("#EDF5FA"), QColor("#DFECF5"), QColor("#E8F1F8"), QColor("#2E76A8") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<NumericalBoard>();
                std::array<std::shared_ptr<bgf::Player<int>>, 2> p = {
                    makeIntPlayer(n1, 1, c1),
                    makeIntPlayer(n2, 2, c2)
                };
                return std::make_unique<TypedSession<int>>(b, p, detectNumerical);
            };
            list.push_back(std::move(g));
        }

        // 4. 5x5 Tic-Tac-Toe (Row 2, Col 1)
        {
            GameInfo g;
            g.id = "five";
            g.title = "5×5 Tic-Tac-Toe";
            g.tagline = "Outscore your opponent in 3-in-a-row chains";
            g.rules = "Play on a 5×5 board until 24 of the 25 squares are filled. "
                      "Each 3-in-a-row line scores 1 point. Highest total score at the end wins!";
            g.glyph = "5×5";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 5;
            g.cols = 5;
            g.blank = ' ';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.showScore = true;
            g.hasAI = true;
            g.theme = { QColor("#FBF1E8"), QColor("#F5E4D5"), QColor("#F9EDE2"), QColor("#C86D3B") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<FiveByFiveBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "five"),
                    makeCharPlayer(n2, 'O', c2, "five")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 5. Word Tic-Tac-Toe (Row 2, Col 2)
        {
            GameInfo g;
            g.id = "word";
            g.title = "Word Tic-Tac-Toe";
            g.tagline = "Place letters A–Z to form a valid 3-letter word";
            g.rules = "Pick a letter from A to Z (or type it on your keyboard) and place it on the 3×3 grid. "
                      "Whoever completes a valid 3-letter English word horizontally, vertically, or diagonally wins!";
            g.glyph = "ABC";
            g.p1Tag = "Letter";
            g.p2Tag = "Letter";
            g.rows = 3;
            g.cols = 3;
            g.blank = ' ';
            g.input = Input::CellLetter;
            g.look = Look::Letters;
            g.hasAI = true;
            g.theme = { QColor("#F7F3E8"), QColor("#EDE5D2"), QColor("#F4EFE2"), QColor("#A67C2E") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<WordBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'A', c1, "word"),
                    makeCharPlayer(n2, 'A', c2, "word")
                };
                return std::make_unique<TypedSession<char>>(b, p, detectWord);
            };
            list.push_back(std::move(g));
        }

        // 6. Infinity Tic-Tac-Toe (Row 2, Col 3)
        {
            GameInfo g;
            g.id = "infinity";
            g.title = "Infinity Tic-Tac-Toe";
            g.tagline = "Only 6 marks survive — oldest pieces fade away";
            g.rules = "Only 6 pieces remain on the 3×3 board at a time. Once 6 marks are down, every new move "
                      "vanishes the oldest piece (shown faded). Line up 3 before yours disappears, or call a Draw!";
            g.glyph = "∞";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 3;
            g.cols = 3;
            g.blank = ' ';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.canCallDraw = true;
            g.theme = { QColor("#EEF6F0"), QColor("#E0EDE4"), QColor("#E9F3EC"), QColor("#3A8760") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<InfinityBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "infinity"),
                    makeCharPlayer(n2, 'O', c2, "infinity")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 7. Misère Tic-Tac-Toe (Row 3, Col 1)
        {
            GameInfo g;
            g.id = "misere";
            g.title = "Misère Tic-Tac-Toe";
            g.tagline = "Avoid making 3-in-a-row — three in a row loses!";
            g.rules = "Reverse Tic-Tac-Toe on a 3×3 grid: force your opponent to complete 3-in-a-row. "
                      "If you line up three of your own marks, you lose!";
            g.glyph = "!3";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 3;
            g.cols = 3;
            g.blank = ' ';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.theme = { QColor("#FBECEF"), QColor("#F4DCE2"), QColor("#F8E6EA"), QColor("#B84A62") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<MisèreBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "misere"),
                    makeCharPlayer(n2, 'O', c2, "misere")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 8. Diamond Tic-Tac-Toe (Row 3, Col 2)
        {
            GameInfo g;
            g.id = "diamond";
            g.title = "Diamond Tic-Tac-Toe";
            g.tagline = "Build a 4-line and a 3-line in two directions";
            g.rules = "Play inside the 25-cell diamond grid. To win, simultaneously hold a line of 4 marks "
                      "in one direction AND a line of 3 marks in a different direction.";
            g.glyph = "◆";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 7;
            g.cols = 7;
            g.blank = '.';
            g.voidValue = ' ';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.theme = { QColor("#EBF6F5"), QColor("#DCECEB"), QColor("#E6F2F1"), QColor("#2B8A82") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<DiamondBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "diamond"),
                    makeCharPlayer(n2, 'O', c2, "diamond")
                };
                return std::make_unique<TypedSession<char>>(b, p, detectDiamond);
            };
            list.push_back(std::move(g));
        }

        // 9. Memory Tic-Tac-Toe (Row 3, Col 3)
        {
            GameInfo g;
            g.id = "memory";
            g.title = "Memory Tic-Tac-Toe";
            g.tagline = "Marks turn into '?' — trust your memory!";
            g.rules = "Every mark you or your opponent places is immediately hidden behind '?'. "
                      "Remember where both players played to complete 3-in-a-row. All tiles reveal when the game ends!";
            g.glyph = "?";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 3;
            g.cols = 3;
            g.blank = ' ';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.memory = true;
            g.theme = { QColor("#F5EFF8"), QColor("#EAE0F0"), QColor("#F1EAF5"), QColor("#7E4E96") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<MemoryXOBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "memory"),
                    makeCharPlayer(n2, 'O', c2, "memory")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 10. 4x4 Moving Tic-Tac-Toe (Row 4, Col 1)
        {
            GameInfo g;
            g.id = "fourbyfour";
            g.title = "4×4 Moving XO";
            g.tagline = "Slide your existing tokens into adjacent squares";
            g.rules = "Each player starts with 4 tokens on the top and bottom rows. "
                      "Click one of your tokens, then click a highlighted adjacent empty square to slide it. "
                      "First to align 3 tokens wins!";
            g.glyph = "4×4";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 4;
            g.cols = 4;
            g.blank = ' ';
            g.input = Input::PieceMove;
            g.look = Look::Shapes;
            g.theme = { QColor("#F2EFFA"), QColor("#E6E0F5"), QColor("#EEEAF8"), QColor("#6C56A6") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<FourByFourBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "fourbyfour"),
                    makeCharPlayer(n2, 'O', c2, "fourbyfour")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' '); });
            };
            list.push_back(std::move(g));
        }

        // 11. Pyramid Tic-Tac-Toe (Row 4, Col 2)
        {
            GameInfo g;
            g.id = "pyramid";
            g.title = "Pyramid Tic-Tac-Toe";
            g.tagline = "Three in a row across the 9-cell pyramid";
            g.rules = "Play on the 3-tier pyramid (1 top cell, 3 middle cells, 5 base cells). "
                      "Align 3 marks horizontally, vertically down the center, or along the pyramid slopes to win.";
            g.glyph = "▲";
            g.p1Tag = "X";
            g.p2Tag = "O";
            g.rows = 3;
            g.cols = 5;
            g.blank = ' ';
            g.voidValue = '#';
            g.input = Input::Cell;
            g.look = Look::Shapes;
            g.theme = { QColor("#FDF4E6"), QColor("#F6E7CE"), QColor("#FAF0DF"), QColor("#C6832C") };
            g.make = [](const std::string &n1, Choice c1, const std::string &n2, Choice c2) {
                auto b = std::make_shared<PyramidBoard>();
                std::array<std::shared_ptr<bgf::Player<char>>, 2> p = {
                    makeCharPlayer(n1, 'X', c1, "pyramid"),
                    makeCharPlayer(n2, 'O', c2, "pyramid")
                };
                return std::make_unique<TypedSession<char>>(
                    b, p, [](const Grid &gr) { return detectNInARow(gr, 3, ' ', '#'); });
            };
            list.push_back(std::move(g));
        }

        return list;
    }();
    return games;
}
} // namespace xo

// ---------------------------------------------------------------------------
// BoardWidget implementation
// ---------------------------------------------------------------------------
BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BoardWidget::setGame(const xo::GameInfo *info)
{
    info_ = info;
    shown_.clear();
    real_.clear();
    owner_.clear();
    lines_.clear();
    hints_.clear();
    hoverR_ = hoverC_ = -1;
    selR_ = selC_ = -1;
    fadeR_ = fadeC_ = -1;
    update();
}

void BoardWidget::setCells(const xo::Grid &shown,
                           const xo::Grid &real,
                           const std::vector<std::vector<int>> &owners)
{
    shown_ = shown;
    real_ = real;
    owner_ = owners;
    update();
}

void BoardWidget::setLines(const std::vector<LineView> &lines)
{
    lines_ = lines;
    update();
}

void BoardWidget::setInteractive(bool on)
{
    interactive_ = on;
    setCursor(on ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void BoardWidget::setActivePlayer(int idx)
{
    activeOwner_ = idx;
    update();
}

void BoardWidget::setHints(const QSet<int> &targets, int selR, int selC)
{
    hints_ = targets;
    selR_ = selR;
    selC_ = selC;
    update();
}

void BoardWidget::setFaded(int r, int c)
{
    fadeR_ = r;
    fadeC_ = c;
    update();
}

void BoardWidget::metrics(double &x0, double &y0, double &cell) const
{
    if (!info_ || info_->rows <= 0 || info_->cols <= 0) {
        x0 = y0 = cell = 0;
        return;
    }
    const double pad = 22.0;
    double availW = std::max(60.0, width() - 2.0 * pad);
    double availH = std::max(60.0, height() - 2.0 * pad);
    cell = std::min(availW / info_->cols, availH / info_->rows);
    double totalW = cell * info_->cols;
    double totalH = cell * info_->rows;
    x0 = (width() - totalW) * 0.5;
    y0 = (height() - totalH) * 0.5;
}

bool BoardWidget::isVoid(int r, int c) const
{
    if (!info_ || info_->voidValue == -1) return false;
    if (r < 0 || r >= static_cast<int>(real_.size())) return false;
    if (c < 0 || c >= static_cast<int>(real_[r].size())) return false;
    return real_[r][c] == info_->voidValue;
}

bool BoardWidget::filled(int v) const
{
    if (!info_) return false;
    return v != info_->blank && v != info_->voidValue;
}

bool BoardWidget::isHot(int r, int c) const
{
    if (!interactive_ || !info_) return false;
    if (r < 0 || r >= info_->rows || c < 0 || c >= info_->cols) return false;
    if (isVoid(r, c)) return false;

    if (info_->input == xo::Input::PieceMove) {
        if (selR_ == r && selC_ == c) return true;
        if (hints_.contains(r * 100 + c)) return true;
        if (r < static_cast<int>(owner_.size()) &&
            c < static_cast<int>(owner_[r].size()) &&
            owner_[r][c] == activeOwner_) {
            return true;
        }
        return false;
    }

    if (info_->input == xo::Input::Column) {
        return !real_.empty() && c < static_cast<int>(real_[0].size()) && real_[0][c] == info_->blank;
    }

    if (r < static_cast<int>(real_.size()) && c < static_cast<int>(real_[r].size())) {
        return real_[r][c] == info_->blank;
    }
    return false;
}

bool BoardWidget::cellAt(const QPoint &pt, int &r, int &c) const
{
    if (!info_) return false;
    double x0 = 0, y0 = 0, cell = 0;
    metrics(x0, y0, cell);
    if (cell <= 1.0) return false;

    int cc = static_cast<int>(std::floor((pt.x() - x0) / cell));
    int rr = static_cast<int>(std::floor((pt.y() - y0) / cell));
    if (rr < 0 || rr >= info_->rows || cc < 0 || cc >= info_->cols) return false;
    if (isVoid(rr, cc)) return false;
    r = rr;
    c = cc;
    return true;
}

void BoardWidget::mouseMoveEvent(QMouseEvent *event)
{
    int r = -1, c = -1;
    cellAt(event->pos(), r, c);
    if (r != hoverR_ || c != hoverC_) {
        hoverR_ = r;
        hoverC_ = c;
        update();
    }
}

void BoardWidget::leaveEvent(QEvent *)
{
    if (hoverR_ != -1 || hoverC_ != -1) {
        hoverR_ = hoverC_ = -1;
        update();
    }
}

void BoardWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !interactive_) return;
    int r = -1, c = -1;
    if (cellAt(event->pos(), r, c)) {
        emit cellClicked(r, c);
    }
}

void BoardWidget::keyPressEvent(QKeyEvent *event)
{
    emit keyTyped(event->key());
    QWidget::keyPressEvent(event);
}

void BoardWidget::drawPiece(QPainter &p,
                            const QPointF &center,
                            double cell,
                            int value,
                            int owner,
                            bool hidden) const
{
    if (!info_) return;
    QColor tone = (owner == 0) ? kP1Main : (owner == 1 ? kP2Main : kNeutralPiece);

    if (hidden) {
        double box = cell * 0.62;
        QRectF r(center.x() - box * 0.5, center.y() - box * 0.5, box, box);
        p.setPen(QPen(info_->theme.accent.darker(115), 1.8));
        p.setBrush(info_->theme.accent.lighter(155));
        p.drawRoundedRect(r, 10, 10);

        QFont f = font();
        f.setBold(true);
        f.setPixelSize(std::max(14, static_cast<int>(cell * 0.42)));
        p.setFont(f);
        p.setPen(info_->theme.accent.darker(130));
        p.drawText(r, Qt::AlignCenter, "?");
        return;
    }

    if (info_->look == xo::Look::Discs) {
        double rad = cell * 0.35;
        QRadialGradient grad(center.x() - rad * 0.28, center.y() - rad * 0.28, rad * 1.45);
        grad.setColorAt(0.0, tone.lighter(132));
        grad.setColorAt(0.75, tone);
        grad.setColorAt(1.0, tone.darker(118));
        p.setPen(QPen(tone.darker(125), 2.0));
        p.setBrush(grad);
        p.drawEllipse(center, rad, rad);

        p.setPen(QPen(QColor(255, 255, 255, 95), 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center, rad * 0.72, rad * 0.72);
        return;
    }

    if (info_->look == xo::Look::Shapes && (value == 'X' || value == 'O')) {
        double rad = cell * 0.27;
        double stroke = std::max(3.2, cell * 0.085);
        if (value == 'X') {
            QPen pen(tone, stroke, Qt::SolidLine, Qt::RoundCap);
            p.setPen(pen);
            p.drawLine(QPointF(center.x() - rad, center.y() - rad),
                       QPointF(center.x() + rad, center.y() + rad));
            p.drawLine(QPointF(center.x() + rad, center.y() - rad),
                       QPointF(center.x() - rad, center.y() + rad));
        } else {
            QPen pen(tone, stroke, Qt::SolidLine, Qt::RoundCap);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(center, rad, rad);
        }
        return;
    }

    QString text = info_->numeric ? QString::number(value)
                                  : QString(QChar(static_cast<char>(value)));
    QFont f = font();
    f.setBold(true);
    f.setPixelSize(std::max(15, static_cast<int>(cell * 0.45)));
    p.setFont(f);
    p.setPen(tone);
    QRectF box(center.x() - cell * 0.45, center.y() - cell * 0.45, cell * 0.9, cell * 0.9);
    p.drawText(box, Qt::AlignCenter, text);
}

void BoardWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (!info_) return;

    double x0 = 0, y0 = 0, cell = 0;
    metrics(x0, y0, cell);
    if (cell <= 1.0) return;

    const double gap = std::clamp(cell * 0.065, 3.0, 8.0);
    const double corner = info_->roundCells ? (cell - gap) * 0.5 : std::clamp(cell * 0.14, 8.0, 16.0);

    if (info_->voidValue == -1) {
        QRectF tray(x0 - 8, y0 - 8, cell * info_->cols + 16, cell * info_->rows + 16);
        p.setPen(QPen(info_->theme.accent.lighter(145), 1.5));
        p.setBrush(info_->theme.panel);
        p.drawRoundedRect(tray, 18, 18);
    }

    QColor activeColor = (activeOwner_ == 0) ? kP1Main : kP2Main;

    for (int r = 0; r < info_->rows; ++r) {
        for (int c = 0; c < info_->cols; ++c) {
            if (isVoid(r, c)) continue;

            QRectF tile(x0 + c * cell + gap * 0.5,
                        y0 + r * cell + gap * 0.5,
                        cell - gap,
                        cell - gap);

            QColor fill = ((r + c) % 2 == 0) ? info_->theme.cellA : info_->theme.cellB;
            QColor stroke = info_->theme.accent.lighter(145);
            double penW = 1.3;

            bool isSelected = (r == selR_ && c == selC_);
            bool isHint = hints_.contains(r * 100 + c);
            bool isHovered = interactive_ && (
                                 (info_->input == xo::Input::Column && hoverC_ == c && isHot(r, c)) ||
                                 (info_->input != xo::Input::Column && hoverR_ == r && hoverC_ == c && isHot(r, c))
                                 );

            if (isSelected) {
                fill = activeColor.lighter(172);
                stroke = activeColor;
                penW = 2.6;
            } else if (isHint) {
                fill = activeColor.lighter(182);
                stroke = activeColor;
                penW = 2.0;
            } else if (isHovered) {
                fill = activeColor.lighter(186);
                stroke = activeColor.lighter(120);
                penW = 2.0;
            }

            p.setPen(QPen(stroke, penW));
            p.setBrush(fill);
            if (info_->roundCells) {
                p.drawEllipse(tile);
            } else {
                p.drawRoundedRect(tile, corner, corner);
            }

            if (isHint) {
                p.setPen(Qt::NoPen);
                p.setBrush(activeColor);
                p.drawEllipse(tile.center(), cell * 0.09, cell * 0.09);
            }

            if (r < static_cast<int>(real_.size()) && c < static_cast<int>(real_[r].size())) {
                int realVal = real_[r][c];
                int shownVal = (r < static_cast<int>(shown_.size()) && c < static_cast<int>(shown_[r].size()))
                                   ? shown_[r][c]
                                   : realVal;
                if (filled(realVal)) {
                    bool hidden = info_->memory && (shownVal == '?');
                    int own = (r < static_cast<int>(owner_.size()) && c < static_cast<int>(owner_[r].size()))
                                  ? owner_[r][c]
                                  : -1;
                    bool isFading = (r == fadeR_ && c == fadeC_);
                    p.save();
                    if (isFading) {
                        p.setOpacity(0.36);
                    }
                    drawPiece(p, tile.center(), cell, realVal, own, hidden);
                    p.restore();
                }
            }
        }
    }

    for (const auto &lv : lines_) {
        QPointF p1(x0 + (lv.seg.c1 + 0.5) * cell, y0 + (lv.seg.r1 + 0.5) * cell);
        QPointF p2(x0 + (lv.seg.c2 + 0.5) * cell, y0 + (lv.seg.r2 + 0.5) * cell);

        QPointF delta = p2 - p1;
        double len = std::hypot(delta.x(), delta.y());
        if (len > 1.0) {
            QPointF unit(delta.x() / len, delta.y() / len);
            double ext = cell * 0.24;
            p1 -= unit * ext;
            p2 += unit * ext;
        }

        QColor lineColor = (lv.owner == 0) ? kP1Main : (lv.owner == 1 ? kP2Main : info_->theme.accent);
        double lineW = std::clamp(cell * 0.11, 5.0, 11.0);

        p.setPen(QPen(QColor(255, 255, 255, 215), lineW + 4.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(p1, p2);

        p.setPen(QPen(lineColor, lineW, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(p1, p2);
    }
}

// ---------------------------------------------------------------------------
// MainWindow implementation
// ---------------------------------------------------------------------------
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("XO Arcade — 11 Board Games");
    resize(1040, 740);
    setMinimumSize(900, 650);

    auto *central = new QWidget(this);
    central->setObjectName("centralwidget");
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    pages_ = new QStackedWidget(central);
    rootLayout->addWidget(pages_);
    setCentralWidget(central);

    setStyleSheet(QString(
                      "QMainWindow, QWidget#centralwidget { background-color: %1; color: %2; }"
                      "QLabel { color: %2; }"
                      "QLineEdit {"
                      "  background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
                      "  padding: 8px 12px; font-size: 14px; color: %2;"
                      "}"
                      "QLineEdit:focus { border-color: #3A7CA5; }"
                      "QComboBox {"
                      "  background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
                      "  padding: 8px 12px; font-size: 14px; color: %2;"
                      "}"
                      "QComboBox:focus { border-color: #3A7CA5; }"
                      "QComboBox::drop-down { border: none; width: 28px; }"
                      ).arg(cssColor(kCanvasBg), cssColor(kInkDark)));

    buildMenuPage();
    buildSetupPage();
    buildGamePage();

    showMenu();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    handleKeyInput(event->key());
    QMainWindow::keyPressEvent(event);
}

void MainWindow::handleKeyInput(int key)
{
    if (!game_ || gameOver_) return;
    if (session_ && session_->playerType(session_->currentIndex()) != bgf::PlayerType::HUMAN) return;

    if (game_->input == xo::Input::CellLetter && key >= Qt::Key_A && key <= Qt::Key_Z) {
        int idx = key - Qt::Key_A;
        if (idx >= 0 && idx < keys_.size() && keys_[idx]->isEnabled()) {
            keys_[idx]->click();
        }
    } else if (game_->input == xo::Input::CellNumber && key >= Qt::Key_1 && key <= Qt::Key_9) {
        int num = key - Qt::Key_0;
        for (QPushButton *btn : keys_) {
            if (btn->isEnabled() && btn->property("val").toInt() == num) {
                btn->click();
                break;
            }
        }
    }
}

void MainWindow::buildMenuPage()
{
    menuPage_ = new QWidget(this);
    auto *outer = new QVBoxLayout(menuPage_);
    outer->setContentsMargins(28, 22, 28, 22);
    outer->setSpacing(14);

    auto *header = new QHBoxLayout();
    auto *titleBox = new QVBoxLayout();
    titleBox->setSpacing(3);

    auto *title = new QLabel("XO Arcade Studio", menuPage_);
    title->setStyleSheet("font-size: 26px; font-weight: 800; color: #242933;");
    auto *sub = new QLabel("Choose any of the 11 classic & variant Tic-Tac-Toe games to play", menuPage_);
    sub->setStyleSheet("font-size: 13px; color: #616A7D;");

    titleBox->addWidget(title);
    titleBox->addWidget(sub);
    header->addLayout(titleBox);
    header->addStretch();

    auto *p1Pill = new QLabel("  ● Player 1: Warm Coral  ", menuPage_);
    p1Pill->setStyleSheet(QString(
                              "background: %1; color: %2; border: 1px solid %3; border-radius: 12px;"
                              "padding: 5px 10px; font-weight: 700; font-size: 12px;"
                              ).arg(cssColor(kP1Soft), cssColor(kP1Main), cssColor(kP1Border)));

    auto *p2Pill = new QLabel("  ● Player 2: Ocean Teal  ", menuPage_);
    p2Pill->setStyleSheet(QString(
                              "background: %1; color: %2; border: 1px solid %3; border-radius: 12px;"
                              "padding: 5px 10px; font-weight: 700; font-size: 12px;"
                              ).arg(cssColor(kP2Soft), cssColor(kP2Main), cssColor(kP2Border)));

    header->addWidget(p1Pill);
    header->addWidget(p2Pill);

    auto *exitBtn = new QPushButton("Exit", menuPage_);
    exitBtn->setCursor(Qt::PointingHandCursor);
    exitBtn->setStyleSheet(
        "QPushButton {"
        "  background: #FFFFFF; color: #242933; border: 1.5px solid #DCD6CC;"
        "  border-radius: 12px; padding: 5px 14px; font-weight: 700; font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "  background: #FDECE6; color: #D95D39; border-color: #E89B82;"
        "}"
        );
    connect(exitBtn, &QPushButton::clicked, this, &QWidget::close);
    header->addWidget(exitBtn);

    outer->addLayout(header);

    auto *scroll = new QScrollArea(menuPage_);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea { background: transparent; } QScrollArea > QWidget > QWidget { background: transparent; }");

    auto *gridHost = new QWidget(scroll);
    auto *grid = new QGridLayout(gridHost);
    grid->setSpacing(14);
    grid->setContentsMargins(4, 4, 4, 8);

    const auto &games = xo::allGames();
    const int cols = 3;
    for (int i = 0; i < static_cast<int>(games.size()); ++i) {
        QPushButton *card = makeCard(games[i], i);
        grid->addWidget(card, i / cols, i % cols);
    }

    scroll->setWidget(gridHost);
    outer->addWidget(scroll, 1);

    pages_->addWidget(menuPage_);
}

QPushButton *MainWindow::makeCard(const xo::GameInfo &g, int index)
{
    auto *btn = new QPushButton(menuPage_);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(132);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    btn->setStyleSheet(QString(
                           "QPushButton {"
                           "  background: #FFFFFF; border: 1.5px solid %1; border-radius: 16px;"
                           "  text-align: left; padding: 14px;"
                           "}"
                           "QPushButton:hover {"
                           "  background: %2; border: 2px solid %3;"
                           "}"
                           ).arg(cssColor(g.theme.accent.lighter(150)),
                                cssColor(g.theme.panel),
                                cssColor(g.theme.accent)));

    auto *lay = new QVBoxLayout(btn);
    lay->setContentsMargins(14, 12, 14, 12);
    lay->setSpacing(6);

    auto *topRow = new QHBoxLayout();
    auto *badge = new QLabel(g.glyph, btn);
    badge->setAlignment(Qt::AlignCenter);
    badge->setFixedSize(44, 34);
    badge->setStyleSheet(QString(
                             "background: %1; color: %2; border-radius: 10px;"
                             "font-weight: 800; font-size: 14px;"
                             ).arg(cssColor(g.theme.cellB), cssColor(g.theme.accent.darker(115))));

    auto *title = new QLabel(g.title, btn);
    title->setStyleSheet("font-size: 16px; font-weight: 700; color: #242933; background: transparent;");

    topRow->addWidget(badge);
    topRow->addSpacing(8);
    topRow->addWidget(title, 1);

    if (g.hasAI) {
        auto *aiTag = new QLabel("Smart AI", btn);
        aiTag->setStyleSheet(
            "background: #E8F3EC; color: #2D7A53; border-radius: 8px;"
            "padding: 3px 8px; font-size: 11px; font-weight: 700;"
            );
        topRow->addWidget(aiTag);
    }

    auto *desc = new QLabel(g.tagline, btn);
    desc->setWordWrap(true);
    desc->setStyleSheet("font-size: 12.5px; color: #616A7D; background: transparent;");

    auto *meta = new QLabel(QString("%1 × %2 board  •  %3 vs %4")
                                .arg(g.rows).arg(g.cols).arg(g.p1Tag, g.p2Tag), btn);
    meta->setStyleSheet(QString("font-size: 11.5px; font-weight: 600; color: %1; background: transparent;")
                            .arg(cssColor(g.theme.accent.darker(110))));

    lay->addLayout(topRow);
    lay->addWidget(desc);
    lay->addStretch();
    lay->addWidget(meta);

    addSoftShadow(btn, 14, 3);

    connect(btn, &QPushButton::clicked, this, [this, index]() {
        showSetup(index, false);
    });

    return btn;
}

void MainWindow::buildSetupPage()
{
    setupPage_ = new QWidget(this);
    auto *outer = new QVBoxLayout(setupPage_);
    outer->setContentsMargins(36, 28, 36, 28);
    outer->setSpacing(18);

    auto *top = new QHBoxLayout();
    auto *backBtn = new QPushButton("← All Games", setupPage_);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
        "padding: 8px 16px; font-weight: 700; color: #242933; }"
        "QPushButton:hover { background: #F3EFE8; }"
        );
    connect(backBtn, &QPushButton::clicked, this, &MainWindow::showMenu);
    top->addWidget(backBtn);
    top->addStretch();
    outer->addLayout(top);

    outer->addStretch(1);

    auto *center = new QWidget(setupPage_);
    center->setMaximumWidth(760);
    auto *cLay = new QVBoxLayout(center);
    cLay->setSpacing(16);

    setupTitle_ = new QLabel("Game Title", center);
    setupTitle_->setAlignment(Qt::AlignCenter);
    setupTitle_->setStyleSheet("font-size: 28px; font-weight: 800; color: #242933;");

    setupRules_ = new QLabel("Rules description", center);
    setupRules_->setAlignment(Qt::AlignCenter);
    setupRules_->setWordWrap(true);
    setupRules_->setStyleSheet(
        "background: #FFFFFF; border: 1.5px solid #E5E0D8; border-radius: 14px;"
        "padding: 14px 18px; font-size: 13.5px; color: #4A5262; line-height: 1.4;"
        );

    cLay->addWidget(setupTitle_);
    cLay->addWidget(setupRules_);

    auto *cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(18);

    for (int i = 0; i < 2; ++i) {
        QColor mainCol = (i == 0) ? kP1Main : kP2Main;
        QColor softCol = (i == 0) ? kP1Soft : kP2Soft;
        QColor bordCol = (i == 0) ? kP1Border : kP2Border;

        setupCard_[i] = new QFrame(center);
        setupCard_[i]->setStyleSheet(QString(
                                         "QFrame { background: #FFFFFF; border: 2px solid %1; border-radius: 16px; }"
                                         ).arg(cssColor(bordCol)));
        addSoftShadow(setupCard_[i], 16, 4);

        auto *pLay = new QVBoxLayout(setupCard_[i]);
        pLay->setContentsMargins(18, 18, 18, 18);
        pLay->setSpacing(10);

        setupHead_[i] = new QLabel(QString("Player %1").arg(i + 1), setupCard_[i]);
        setupHead_[i]->setStyleSheet(QString(
                                         "background: %1; color: %2; border-radius: 10px; padding: 8px 12px;"
                                         "font-size: 15px; font-weight: 800; border: none;"
                                         ).arg(cssColor(softCol), cssColor(mainCol)));

        auto *nameLbl = new QLabel("Name", setupCard_[i]);
        nameLbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #616A7D; border: none;");
        nameEdit_[i] = new QLineEdit(setupCard_[i]);

        auto *typeLbl = new QLabel("Controller", setupCard_[i]);
        typeLbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #616A7D; border: none;");
        typeCombo_[i] = new QComboBox(setupCard_[i]);
        typeCombo_[i]->addItem("Human Player", static_cast<int>(xo::Choice::Human));
        typeCombo_[i]->addItem("Random Computer", static_cast<int>(xo::Choice::Random));

        connect(typeCombo_[i], QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this]() { updatePlaceholders(); });

        pLay->addWidget(setupHead_[i]);
        pLay->addWidget(nameLbl);
        pLay->addWidget(nameEdit_[i]);
        pLay->addWidget(typeLbl);
        pLay->addWidget(typeCombo_[i]);

        cardsRow->addWidget(setupCard_[i], 1);
    }

    cLay->addLayout(cardsRow);

    startBtn_ = new QPushButton("Start Match →", center);
    startBtn_->setCursor(Qt::PointingHandCursor);
    startBtn_->setMinimumHeight(48);
    startBtn_->setStyleSheet(
        "QPushButton { background: #2A7B9B; color: #FFFFFF; border: none; border-radius: 14px;"
        "font-size: 16px; font-weight: 800; padding: 10px 28px; }"
        "QPushButton:hover { background: #226681; }"
        );
    connect(startBtn_, &QPushButton::clicked, this, &MainWindow::startFromSetup);

    cLay->addWidget(startBtn_);

    auto *centerWrap = new QHBoxLayout();
    centerWrap->addStretch();
    centerWrap->addWidget(center, 1);
    centerWrap->addStretch();
    outer->addLayout(centerWrap);

    outer->addStretch(2);
    pages_->addWidget(setupPage_);
}

void MainWindow::buildGamePage()
{
    gamePage_ = new QWidget(this);
    auto *outer = new QVBoxLayout(gamePage_);
    outer->setContentsMargins(24, 16, 24, 18);
    outer->setSpacing(12);

    auto *nav = new QHBoxLayout();
    auto *menuBtn = new QPushButton("← Games", gamePage_);
    menuBtn->setCursor(Qt::PointingHandCursor);
    menuBtn->setStyleSheet(
        "QPushButton { background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
        "padding: 7px 14px; font-weight: 700; color: #242933; }"
        "QPushButton:hover { background: #F3EFE8; }"
        );
    connect(menuBtn, &QPushButton::clicked, this, &MainWindow::showMenu);

    auto *playersBtn = new QPushButton("Players", gamePage_);
    playersBtn->setCursor(Qt::PointingHandCursor);
    playersBtn->setStyleSheet(
        "QPushButton { background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
        "padding: 7px 14px; font-weight: 700; color: #242933; }"
        "QPushButton:hover { background: #F3EFE8; }"
        );
    connect(playersBtn, &QPushButton::clicked, this, [this]() {
        if (gameIndex_ >= 0) showSetup(gameIndex_, true);
    });

    gameTitle_ = new QLabel("Game", gamePage_);
    gameTitle_->setAlignment(Qt::AlignCenter);
    gameTitle_->setStyleSheet("font-size: 20px; font-weight: 800; color: #242933;");

    drawBtn_ = new QPushButton("Call Draw", gamePage_);
    drawBtn_->setCursor(Qt::PointingHandCursor);
    drawBtn_->setVisible(false);
    drawBtn_->setStyleSheet(
        "QPushButton { background: #FDF3E2; border: 1.5px solid #E3BA78; border-radius: 10px;"
        "padding: 7px 14px; font-weight: 700; color: #8A5A12; }"
        "QPushButton:hover { background: #FAE6C3; }"
        );
    connect(drawBtn_, &QPushButton::clicked, this, &MainWindow::callDraw);

    auto *restartBtn = new QPushButton("↻ Restart", gamePage_);
    restartBtn->setCursor(Qt::PointingHandCursor);
    restartBtn->setStyleSheet(
        "QPushButton { background: #FFFFFF; border: 1.5px solid #DCD6CC; border-radius: 10px;"
        "padding: 7px 14px; font-weight: 700; color: #242933; }"
        "QPushButton:hover { background: #F3EFE8; }"
        );
    connect(restartBtn, &QPushButton::clicked, this, &MainWindow::startGame);

    nav->addWidget(menuBtn);
    nav->addWidget(playersBtn);
    nav->addStretch();
    nav->addWidget(gameTitle_);
    nav->addStretch();
    nav->addWidget(drawBtn_);
    nav->addWidget(restartBtn);
    outer->addLayout(nav);

    auto *hud = new QHBoxLayout();
    hud->setSpacing(12);

    chip_[0] = new QLabel("Player 1", gamePage_);
    chip_[1] = new QLabel("Player 2", gamePage_);
    for (int i = 0; i < 2; ++i) {
        chip_[i]->setAlignment(Qt::AlignCenter);
        chip_[i]->setMinimumWidth(190);
    }

    status_ = new QLabel("Ready", gamePage_);
    status_->setAlignment(Qt::AlignCenter);
    status_->setStyleSheet(
        "background: #FFFFFF; border: 1.5px solid #E5E0D8; border-radius: 12px;"
        "padding: 8px 16px; font-size: 14px; font-weight: 700; color: #242933;"
        );

    hud->addWidget(chip_[0]);
    hud->addWidget(status_, 1);
    hud->addWidget(chip_[1]);
    outer->addLayout(hud);

    auto *work = new QHBoxLayout();
    work->setSpacing(16);

    board_ = new BoardWidget(gamePage_);
    connect(board_, &BoardWidget::cellClicked, this, &MainWindow::onCellClicked);
    connect(board_, &BoardWidget::keyTyped, this, &MainWindow::handleKeyInput);
    work->addWidget(board_, 1);

    paletteBox_ = new QWidget(gamePage_);
    paletteBox_->setFixedWidth(250);
    paletteBox_->setStyleSheet(
        "QWidget#paletteBox { background: #FFFFFF; border: 1.5px solid #E5E0D8; border-radius: 16px; }"
        );
    paletteBox_->setObjectName("paletteBox");
    auto *palOuter = new QVBoxLayout(paletteBox_);
    palOuter->setContentsMargins(14, 14, 14, 14);
    palOuter->setSpacing(10);

    auto *palHead = new QLabel("Choose Token", paletteBox_);
    palHead->setAlignment(Qt::AlignCenter);
    palHead->setStyleSheet("font-size: 14px; font-weight: 800; color: #242933;");
    palOuter->addWidget(palHead);

    paletteHolder_ = new QWidget(paletteBox_);
    paletteLayout_ = new QGridLayout(paletteHolder_);
    paletteLayout_->setSpacing(6);
    paletteLayout_->setContentsMargins(0, 0, 0, 0);
    palOuter->addWidget(paletteHolder_);
    palOuter->addStretch();

    paletteGroup_ = new QButtonGroup(this);
    paletteGroup_->setExclusive(true);

    paletteBox_->setVisible(false);
    work->addWidget(paletteBox_);

    outer->addLayout(work, 1);

    pages_->addWidget(gamePage_);
}

void MainWindow::showMenu()
{
    ++token_;
    gameOver_ = true;
    pages_->setCurrentWidget(menuPage_);
}

void MainWindow::showSetup(int index, bool keepChoices)
{
    const auto &games = xo::allGames();
    if (index < 0 || index >= static_cast<int>(games.size())) return;

    ++token_;
    gameOver_ = true;
    gameIndex_ = index;
    game_ = &games[index];

    setupTitle_->setText(game_->title);
    setupRules_->setText(game_->rules);

    setupHead_[0]->setText(QString("Player 1  (%1)").arg(game_->p1Tag));
    setupHead_[1]->setText(QString("Player 2  (%1)").arg(game_->p2Tag));

    for (int i = 0; i < 2; ++i) {
        xo::Choice prev = keepChoices ? choices_[i]
                                      : (i == 0 ? xo::Choice::Human
                                                : (game_->hasAI ? xo::Choice::Smart : xo::Choice::Random));

        typeCombo_[i]->blockSignals(true);
        typeCombo_[i]->clear();
        typeCombo_[i]->addItem("Human Player", static_cast<int>(xo::Choice::Human));
        typeCombo_[i]->addItem("Random Computer", static_cast<int>(xo::Choice::Random));
        if (game_->hasAI) {
            typeCombo_[i]->addItem("Smart AI", static_cast<int>(xo::Choice::Smart));
        }

        if (!game_->hasAI && prev == xo::Choice::Smart) {
            prev = xo::Choice::Random;
        }
        int comboIdx = typeCombo_[i]->findData(static_cast<int>(prev));
        typeCombo_[i]->setCurrentIndex(comboIdx >= 0 ? comboIdx : 0);
        typeCombo_[i]->blockSignals(false);

        if (!keepChoices) {
            nameEdit_[i]->clear();
        }
    }

    startBtn_->setStyleSheet(QString(
                                 "QPushButton { background: %1; color: #FFFFFF; border: none; border-radius: 14px;"
                                 "font-size: 16px; font-weight: 800; padding: 10px 28px; }"
                                 "QPushButton:hover { background: %2; }"
                                 ).arg(cssColor(game_->theme.accent), cssColor(game_->theme.accent.darker(115))));

    updatePlaceholders();
    pages_->setCurrentWidget(setupPage_);
}

void MainWindow::updatePlaceholders()
{
    for (int i = 0; i < 2; ++i) {
        auto choice = static_cast<xo::Choice>(typeCombo_[i]->currentData().toInt());
        if (choice == xo::Choice::Smart) {
            nameEdit_[i]->setPlaceholderText(QString("Player %1").arg(i + 1));
        } else if (choice == xo::Choice::Random) {
            nameEdit_[i]->setPlaceholderText(QString("Player %1").arg(i + 1));
        } else {
            nameEdit_[i]->setPlaceholderText(QString("Player %1").arg(i + 1));
        }
    }
}

void MainWindow::startFromSetup()
{
    if (!game_) return;
    for (int i = 0; i < 2; ++i) {
        choices_[i] = static_cast<xo::Choice>(typeCombo_[i]->currentData().toInt());
        QString raw = nameEdit_[i]->text().trimmed();
        if (raw.isEmpty()) {
            raw = nameEdit_[i]->placeholderText();
        }
        names_[i] = raw;
    }
    startGame();
}

void MainWindow::startGame()
{
    if (!game_) return;

    ++token_;
    gameOver_ = false;
    forcedDraw_ = false;
    selR_ = selC_ = -1;
    pickValue_ = 0;
    lines_.clear();
    known_.clear();
    order_.clear();

    session_ = game_->make(names_[0].toStdString(), choices_[0],
                           names_[1].toStdString(), choices_[1]);

    owners_.assign(game_->rows, std::vector<int>(game_->cols, -1));
    xo::Grid initial = session_->grid(false);

    if (game_->id == "fourbyfour") {
        for (int r = 0; r < game_->rows; ++r) {
            for (int c = 0; c < game_->cols; ++c) {
                if (initial[r][c] == 'X') owners_[r][c] = 0;
                else if (initial[r][c] == 'O') owners_[r][c] = 1;
            }
        }
    }

    gameTitle_->setText(game_->title);
    drawBtn_->setVisible(game_->canCallDraw);
    drawBtn_->setEnabled(true);

    board_->setGame(game_);
    board_->setLines({});
    board_->setHints({}, -1, -1);
    board_->setFaded(-1, -1);

    buildPalette();
    refreshBoard();

    pages_->setCurrentWidget(gamePage_);
    beginTurn();
}

void MainWindow::buildPalette()
{
    for (QPushButton *b : keys_) {
        paletteGroup_->removeButton(b);
        paletteLayout_->removeWidget(b);
        delete b;
    }
    keys_.clear();

    bool needsPalette = (game_->input == xo::Input::CellLetter ||
                         game_->input == xo::Input::CellNumber);
    paletteBox_->setVisible(needsPalette);
    if (!needsPalette) return;

    if (game_->input == xo::Input::CellLetter) {
        for (int i = 0; i < 26; ++i) {
            char ch = static_cast<char>('A' + i);
            auto *btn = new QPushButton(QString(QChar(ch)), paletteHolder_);
            btn->setCheckable(true);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFixedHeight(36);
            btn->setProperty("val", static_cast<int>(ch));
            paletteGroup_->addButton(btn, ch);
            paletteLayout_->addWidget(btn, i / 5, i % 5);
            keys_.push_back(btn);

            connect(btn, &QPushButton::clicked, this, [this, ch]() {
                pickValue_ = static_cast<int>(ch);
                updatePalette();
            });
        }
        pickValue_ = 'A';
    } else if (game_->input == xo::Input::CellNumber) {
        const int nums[9] = {1, 3, 5, 7, 9, 2, 4, 6, 8};
        for (int i = 0; i < 9; ++i) {
            int val = nums[i];
            auto *btn = new QPushButton(QString::number(val), paletteHolder_);
            btn->setCheckable(true);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setFixedHeight(44);
            btn->setProperty("val", val);
            paletteGroup_->addButton(btn, val);
            paletteLayout_->addWidget(btn, i / 3, i % 3);
            keys_.push_back(btn);

            connect(btn, &QPushButton::clicked, this, [this, val]() {
                pickValue_ = val;
                updatePalette();
            });
        }
        pickValue_ = 1;
    }

    updatePalette();
}

void MainWindow::updatePalette()
{
    if (!paletteBox_->isVisible() || !session_) return;

    int cur = session_->currentIndex();
    bool humanTurn = !gameOver_ && (session_->playerType(cur) == bgf::PlayerType::HUMAN);
    QColor activeCol = (cur == 0) ? kP1Main : kP2Main;
    QColor softCol = (cur == 0) ? kP1Soft : kP2Soft;

    if (game_->input == xo::Input::CellLetter) {
        for (QPushButton *btn : keys_) {
            int val = btn->property("val").toInt();
            bool selected = (val == pickValue_);
            btn->setEnabled(humanTurn);
            btn->setChecked(selected);
            btn->setStyleSheet(QString(
                                   "QPushButton { background: %1; color: %2; border: 1.5px solid %3;"
                                   "border-radius: 8px; font-weight: 800; font-size: 13px; }"
                                   "QPushButton:hover:enabled { border-color: %4; }"
                                   ).arg(selected ? cssColor(activeCol) : "#F8F6F2",
                                        selected ? "#FFFFFF" : cssColor(kInkDark),
                                        selected ? cssColor(activeCol) : "#DCD6CC",
                                        cssColor(activeCol)));
        }
        return;
    }

    if (game_->input == xo::Input::CellNumber) {
        std::set<int> used;
        xo::Grid g = session_->grid(false);
        for (const auto &row : g) {
            for (int v : row) {
                if (v != 0) used.insert(v);
            }
        }

        int firstValid = 0;
        bool currentValid = false;

        for (QPushButton *btn : keys_) {
            int val = btn->property("val").toInt();
            bool matchesParity = (cur == 0) ? (val % 2 == 1) : (val % 2 == 0);
            bool available = humanTurn && matchesParity && !used.count(val);
            if (available) {
                if (firstValid == 0) firstValid = val;
                if (val == pickValue_) currentValid = true;
            }
        }
        if (!currentValid) {
            pickValue_ = firstValid;
        }

        for (QPushButton *btn : keys_) {
            int val = btn->property("val").toInt();
            bool matchesParity = (cur == 0) ? (val % 2 == 1) : (val % 2 == 0);
            bool available = humanTurn && matchesParity && !used.count(val);
            bool selected = available && (val == pickValue_);

            btn->setEnabled(available);
            btn->setChecked(selected);
            btn->setStyleSheet(QString(
                                   "QPushButton { background: %1; color: %2; border: 1.5px solid %3;"
                                   "border-radius: 10px; font-weight: 800; font-size: 15px; }"
                                   "QPushButton:disabled { background: #F1EFEA; color: #B5B0A6; border-color: #E5E0D8; }"
                                   ).arg(selected ? cssColor(activeCol) : (available ? cssColor(softCol) : "#F1EFEA"),
                                        selected ? "#FFFFFF" : (available ? cssColor(activeCol) : "#B5B0A6"),
                                        selected ? cssColor(activeCol) : "#DCD6CC"));
        }
    }
}

void MainWindow::onCellClicked(int r, int c)
{
    if (!game_ || !session_ || gameOver_) return;

    int cur = session_->currentIndex();
    if (session_->playerType(cur) != bgf::PlayerType::HUMAN) return;

    if (game_->input == xo::Input::PieceMove) {
        xo::Grid g = session_->grid(false);
        if (owners_[r][c] == cur && g[r][c] != game_->blank) {
            if (selR_ == r && selC_ == c) {
                selR_ = selC_ = -1;
                board_->setHints({}, -1, -1);
                setStatus(turnText(cur));
                return;
            }
            QSet<int> targets;
            auto moves = session_->validMoves(cur);
            for (const auto &m : moves) {
                if (m.fr == r && m.fc == c) {
                    targets.insert(m.r * 100 + m.c);
                }
            }
            selR_ = r;
            selC_ = c;
            board_->setHints(targets, selR_, selC_);
            if (targets.isEmpty()) {
                setStatus(QString("%1: that token is blocked — pick another").arg(names_[cur]));
            } else {
                setStatus(QString("%1: click a highlighted square to slide").arg(names_[cur]));
            }
            return;
        }

        if (selR_ >= 0 && selC_ >= 0) {
            bool isTarget = false;
            for (const auto &m : session_->validMoves(cur)) {
                if (m.fr == selR_ && m.fc == selC_ && m.r == r && m.c == c) {
                    isTarget = true;
                    break;
                }
            }
            if (isTarget) {
                int sym = session_->playerSymbol(cur);
                tryMove(r, c, sym, selR_, selC_);
            }
        }
    }

    if (game_->input == xo::Input::Column) {
        int sym = session_->playerSymbol(cur);
        tryMove(0, c, sym);
        return;
    }

    if (game_->input == xo::Input::CellLetter) {
        if (pickValue_ < 'A' || pickValue_ > 'Z') return;
        tryMove(r, c, pickValue_);
        return;
    }

    if (game_->input == xo::Input::CellNumber) {
        if (pickValue_ < 1 || pickValue_ > 9) return;
        tryMove(r, c, pickValue_);
        return;
    }

    int sym = session_->playerSymbol(cur);
    tryMove(r, c, sym);
}

bool MainWindow::tryMove(int r, int c, int value, int fromR, int fromC)
{
    if (!session_ || gameOver_) return false;

    int mover = session_->currentIndex();
    xo::Grid before = session_->grid(false);

    if (!session_->submit(r, c, value, fromR, fromC)) {
        return false;
    }

    selR_ = selC_ = -1;
    board_->setHints({}, -1, -1);
    afterMove(before, mover);
    return true;
}

void MainWindow::afterMove(const xo::Grid &before, int mover)
{
    xo::Grid after = session_->grid(false);

    if (game_->input == xo::Input::PieceMove) {
        int srcR = -1, srcC = -1, dstR = -1, dstC = -1;
        for (int r = 0; r < game_->rows; ++r) {
            for (int c = 0; c < game_->cols; ++c) {
                if (before[r][c] != game_->blank && after[r][c] == game_->blank) {
                    srcR = r;
                    srcC = c;
                } else if (before[r][c] == game_->blank && after[r][c] != game_->blank) {
                    dstR = r;
                    dstC = c;
                }
            }
        }
        if (srcR >= 0 && dstR >= 0) {
            owners_[dstR][dstC] = owners_[srcR][srcC];
            owners_[srcR][srcC] = -1;
        }
    } else {
        for (int r = 0; r < game_->rows; ++r) {
            for (int c = 0; c < game_->cols; ++c) {
                if (before[r][c] == game_->blank && after[r][c] != game_->blank) {
                    owners_[r][c] = mover;
                    if (game_->id == "infinity") {
                        order_.push_back({r, c});
                    }
                } else if (before[r][c] != game_->blank && after[r][c] == game_->blank) {
                    owners_[r][c] = -1;
                }
            }
        }
    }

    if (game_->id == "infinity") {
        while (!order_.empty() && after[order_.front().first][order_.front().second] == game_->blank) {
            order_.pop_front();
        }
        if (order_.size() >= 6 && session_->status() == bgf::GameStatus::IN_PROGRESS) {
            board_->setFaded(order_.front().first, order_.front().second);
        } else {
            board_->setFaded(-1, -1);
        }
    }

    if (session_->detector) {
        std::vector<xo::Seg> currentSegs = session_->detector(after);
        std::set<std::string> currentKeys;
        for (const auto &seg : currentSegs) {
            std::string k = seg.key();
            currentKeys.insert(k);
            if (!known_.count(k)) {
                known_.insert(k);
                lines_.push_back({seg, mover});
            }
        }
        lines_.erase(
            std::remove_if(lines_.begin(), lines_.end(), [&](const LineView &lv) {
                return !currentKeys.count(lv.seg.key());
            }),
            lines_.end()
            );
        known_ = std::move(currentKeys);
    }

    board_->setLines(lines_);
    refreshBoard();

    if (session_->status() != bgf::GameStatus::IN_PROGRESS) {
        finishGame();
    } else {
        beginTurn();
    }
}

void MainWindow::beginTurn()
{
    if (!session_ || gameOver_) return;

    int cur = session_->currentIndex();
    bool humanTurn = (session_->playerType(cur) == bgf::PlayerType::HUMAN);

    board_->setActivePlayer(cur);
    board_->setInteractive(humanTurn);
    updateChips();
    updatePalette();
    setStatus(turnText(cur));

    if (!humanTurn) {
        scheduleAI();
    }
}

void MainWindow::scheduleAI()
{
    int currentToken = token_;
    QTimer::singleShot(360, this, [this, currentToken]() {
        if (currentToken == token_) {
            runAI();
        }
    });
}

void MainWindow::runAI()
{
    if (!session_ || gameOver_) return;
    int mover = session_->currentIndex();
    if (session_->playerType(mover) == bgf::PlayerType::HUMAN) return;

    xo::Grid before = session_->grid(false);
    if (session_->stepAI()) {
        afterMove(before, mover);
    }
}

void MainWindow::refreshBoard()
{
    if (!session_) return;
    bool useDisplay = game_->memory && !gameOver_;
    xo::Grid shown = session_->grid(useDisplay);
    xo::Grid real = session_->grid(false);
    board_->setCells(shown, real, owners_);
    updateChips();
}

int MainWindow::scoreOf(int owner) const
{
    int count = 0;
    for (const auto &lv : lines_) {
        if (lv.owner == owner) ++count;
    }
    return count;
}

void MainWindow::updateChips()
{
    if (!session_ || !game_) return;
    int cur = session_->currentIndex();

    for (int i = 0; i < 2; ++i) {
        QColor mainCol = (i == 0) ? kP1Main : kP2Main;
        QColor softCol = (i == 0) ? kP1Soft : kP2Soft;
        bool active = (!gameOver_ && cur == i);

        QString tag = (i == 0) ? game_->p1Tag : game_->p2Tag;
        QString label = QString("%1  (%2)").arg(names_[i], tag);
        if (game_->showScore) {
            label += QString("  •  %1 pt%2").arg(scoreOf(i)).arg(scoreOf(i) == 1 ? "" : "s");
        }

        chip_[i]->setText(label);
        chip_[i]->setStyleSheet(QString(
                                    "background: %1; color: %2; border: %3px solid %4; border-radius: 12px;"
                                    "padding: 8px 14px; font-size: 13.5px; font-weight: %5;"
                                    ).arg(active ? cssColor(softCol) : "#FFFFFF",
                                         active ? cssColor(mainCol) : cssColor(kInkDark),
                                         active ? "2.2" : "1.5",
                                         active ? cssColor(mainCol) : "#DCD6CC",
                                         active ? "800" : "600"));
    }
}

void MainWindow::setStatus(const QString &text)
{
    status_->setText(text);
}

QString MainWindow::turnText(int idx) const
{
    if (!session_ || !game_) return "";
    bool isBot = (session_->playerType(idx) != bgf::PlayerType::HUMAN);
    if (isBot) {
        return QString("%1 is thinking…").arg(names_[idx]);
    }
    if (game_->input == xo::Input::PieceMove) {
        return QString("%1's turn — select one of your pieces").arg(names_[idx]);
    }
    if (game_->input == xo::Input::Column) {
        return QString("%1's turn — click a column to drop a disc").arg(names_[idx]);
    }
    if (game_->input == xo::Input::CellLetter) {
        return QString("%1's turn — pick a letter (%2) and click a square")
            .arg(names_[idx], QString(QChar(static_cast<char>(pickValue_))));
    }
    if (game_->input == xo::Input::CellNumber) {
        return QString("%1's turn — pick a number (%2) and click a square")
            .arg(names_[idx]).arg(pickValue_);
    }
    return QString("%1's turn").arg(names_[idx]);
}

void MainWindow::callDraw()
{
    if (gameOver_) return;
    forcedDraw_ = true;
    finishGame();
}

void MainWindow::finishGame()
{
    ++token_;
    gameOver_ = true;
    board_->setInteractive(false);
    board_->setHints({}, -1, -1);
    board_->setFaded(-1, -1);
    drawBtn_->setEnabled(false);
    updatePalette();

    refreshBoard();

    bgf::GameStatus st = forcedDraw_ ? bgf::GameStatus::DRAW : session_->status();
    int activeIdx = session_->currentIndex();
    int winnerIdx = -1;

    if (st == bgf::GameStatus::WIN) {
        winnerIdx = activeIdx;
    } else if (st == bgf::GameStatus::LOSE) {
        winnerIdx = 1 - activeIdx;
    }

    if (winnerIdx >= 0) {
        setStatus(QString("🏆 %1 wins!").arg(names_[winnerIdx]));
    } else {
        setStatus("🤝 Match ended in a Draw!");
    }

    showResultDialog();
}

void MainWindow::showResultDialog()
{
    bgf::GameStatus st = forcedDraw_ ? bgf::GameStatus::DRAW : session_->status();
    int activeIdx = session_->currentIndex();
    int winnerIdx = -1;

    if (st == bgf::GameStatus::WIN) {
        winnerIdx = activeIdx;
    } else if (st == bgf::GameStatus::LOSE) {
        winnerIdx = 1 - activeIdx;
    }

    bool p1Human = (choices_[0] == xo::Choice::Human);
    bool p2Human = (choices_[1] == xo::Choice::Human);

    QString headline;
    QString subtitle;
    QColor badgeBg;
    QColor badgeFg;

    if (winnerIdx == -1) {
        headline = "Draw!";
        subtitle = forcedDraw_
                       ? "Players agreed to end the Infinity match in a draw."
                       : QString("%1 and %2 tied on %3.")
                             .arg(names_[0], names_[1], game_->title);
        badgeBg = QColor("#F3EFE8");
        badgeFg = QColor("#5B5377");
    } else if (p1Human && !p2Human) {
        if (winnerIdx == 0) {
            headline = "You Won!";
            subtitle = QString("Congratulations %1 — you defeated %2!")
                           .arg(names_[0], names_[1]);
            badgeBg = kP1Soft;
            badgeFg = kP1Main;
        } else {
            headline = "You Lost!";
            subtitle = QString("%1 won this round. Ready for a rematch?")
                           .arg(names_[1]);
            badgeBg = kP2Soft;
            badgeFg = kP2Main;
        }
    } else if (!p1Human && p2Human) {
        if (winnerIdx == 1) {
            headline = "You Won!";
            subtitle = QString("Congratulations %1 — you defeated %2!")
                           .arg(names_[1], names_[0]);
            badgeBg = kP2Soft;
            badgeFg = kP2Main;
        } else {
            headline = "You Lost!";
            subtitle = QString("%1 won this round. Ready for a rematch?")
                           .arg(names_[0]);
            badgeBg = kP1Soft;
            badgeFg = kP1Main;
        }
    } else {
        headline = QString("%1 Won!").arg(names_[winnerIdx]);
        subtitle = (st == bgf::GameStatus::LOSE)
                       ? QString("%1 completed 3-in-a-row in Misère and lost.").arg(names_[1 - winnerIdx])
                       : QString("Great match on %1!").arg(game_->title);
        badgeBg = (winnerIdx == 0) ? kP1Soft : kP2Soft;
        badgeFg = (winnerIdx == 0) ? kP1Main : kP2Main;
    }

    if (game_->showScore) {
        subtitle += QString("\nFinal Score — %1: %2  |  %3: %4")
                        .arg(names_[0]).arg(scoreOf(0))
                        .arg(names_[1]).arg(scoreOf(1));
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Match Result");
    dlg.setModal(true);
    dlg.setMinimumWidth(380);
    dlg.setStyleSheet("QDialog { background: #FFFFFF; border-radius: 18px; }");

    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(26, 24, 26, 22);
    lay->setSpacing(14);

    auto *banner = new QLabel(headline, &dlg);
    banner->setAlignment(Qt::AlignCenter);
    banner->setStyleSheet(QString(
                              "background: %1; color: %2; border-radius: 14px; padding: 14px 18px;"
                              "font-size: 26px; font-weight: 900;"
                              ).arg(cssColor(badgeBg), cssColor(badgeFg)));

    auto *subLbl = new QLabel(subtitle, &dlg);
    subLbl->setAlignment(Qt::AlignCenter);
    subLbl->setWordWrap(true);
    subLbl->setStyleSheet("font-size: 14px; color: #4A5262;");

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);

    auto *menuBtn = new QPushButton("All Games", &dlg);
    menuBtn->setCursor(Qt::PointingHandCursor);
    menuBtn->setMinimumHeight(40);
    menuBtn->setStyleSheet(
        "QPushButton { background: #F5F2EC; border: 1.5px solid #DCD6CC; border-radius: 10px;"
        "font-weight: 700; color: #242933; padding: 6px 14px; }"
        "QPushButton:hover { background: #EBE6DD; }"
        );

    auto *againBtn = new QPushButton("Play Again", &dlg);
    againBtn->setCursor(Qt::PointingHandCursor);
    againBtn->setMinimumHeight(40);
    againBtn->setStyleSheet(QString(
                                "QPushButton { background: %1; border: none; border-radius: 10px;"
                                "font-weight: 800; color: #FFFFFF; padding: 6px 18px; }"
                                "QPushButton:hover { background: %2; }"
                                ).arg(cssColor(badgeFg), cssColor(badgeFg.darker(115))));

    connect(menuBtn, &QPushButton::clicked, &dlg, [&]() {
        dlg.accept();
        showMenu();
    });
    connect(againBtn, &QPushButton::clicked, &dlg, [&]() {
        dlg.accept();
        startGame();
    });

    btnRow->addWidget(menuBtn, 1);
    btnRow->addWidget(againBtn, 1);

    lay->addWidget(banner);
    lay->addWidget(subLbl);
    lay->addSpacing(4);
    lay->addLayout(btnRow);

    dlg.exec();
}