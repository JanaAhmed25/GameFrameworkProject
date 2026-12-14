#include "Diamond_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {
    const int DX[4] = { 0, 1, 1,  1 };
    const int DY[4] = { 1, 0, 1, -1 };
}

DiamondBoard :: DiamondBoard() : bgf :: Board<char>(size, size, INVALID) {
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) {
            if (isPlayable(i, j)) board[i][j] = BLANK;
        }
    }
}

bool DiamondBoard :: isPlayable(int x, int y) {
    if (x < 0 || x >= size || y < 0 || y >= size) return false;
    return abs(x - radius) + abs(y - radius) <= radius;
}

array<int, 4> DiamondBoard :: longestRuns(const vector<vector<char>>& grid, char symbol) {
    array<int, 4> best = { 0, 0, 0, 0 };
    int n = static_cast<int>(grid.size());
 
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (grid[i][j] != symbol) continue;
 
            for (int d = 0; d < 4; ++d) {
                int len = 0;
                int x = i, y = j;
                while (x >= 0 && x < n && y >= 0 && y < n && grid[x][y] == symbol) {
                    ++len;
                    x += DX[d];
                    y += DY[d];
                }
                best[d] = max(best[d], len);
            }
        }
    }
    return best;
}

bool DiamondBoard :: update_board(const bgf :: Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !isPlayable(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard :: undo_move(const bgf :: Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !isPlayable(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard :: is_win(const bgf :: Player<char>& player) const {
    array<int, 4> runs = longestRuns(board, player.get_symbol());

    for (int four = 0; four < 4; ++four) {
        if (runs[four] < 4) continue;
        for (int three = 0; three < 4; ++three) {
            if (three != four && runs[three] >= 3) return true;
        }
    }
    return false;
}

bool DiamondBoard :: is_draw(const bgf :: Player<char>& player) const {
    return n_moves == totalCells && !is_win(player);
}

vector<bgf :: Move<char>> DiamondBoard :: get_valid_moves(char symbol) const {
    vector<bgf :: Move<char>> moves;
    moves.reserve(totalCells - n_moves);
 
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (isPlayable(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

DiamondConsoleUI :: DiamondConsoleUI() : bgf :: ConsoleUI<char>(2) {}

array<shared_ptr<bgf :: Player<char>>, 2> DiamondConsoleUI :: setup_players() {
    array<shared_ptr<bgf :: Player<char>>, 2> players;
    const string labels[2] = { "Player X", "Player O" };
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        string name = prompt_player_name(labels[i]);
        bgf :: PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf :: PlayerType :: AI) {
            display_message("Smart AI is not available for Diamond. Using a Random player instead.");
            type = bgf :: PlayerType :: RANDOM;
        }
        if (type == bgf :: PlayerType :: RANDOM) {
            players[i] = make_shared<bgf :: RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<bgf :: Player<char>>(name, symbols[i], bgf :: PlayerType :: HUMAN);
        }
    }
    return players;
}

optional<bgf :: Move<char>> DiamondConsoleUI :: get_human_move(const bgf :: Player<char>& player) {
    int x, y;
    cout << endl << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 6, inside the diamond): ";

    while (true) {
        if (!(cin >> x >> y)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter two numbers (row column): ";
            continue;
        }
        if (!DiamondBoard::isPlayable(x, y)) {
            cout << "That cell is outside the diamond. Enter row and column again: ";
            continue;
        }
        return bgf :: Move<char>(x, y, player.get_symbol());
    }
}