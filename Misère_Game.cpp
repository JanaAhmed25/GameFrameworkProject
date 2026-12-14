#include "Misère_Game.h"
#include <iostream>
#include <string>
#include <limits>

MisèreBoard :: MisèreBoard() : bgf :: Board<char>(3, 3, BLANK) {}

bool MisèreBoard :: update_board(const bgf :: Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MisèreBoard :: undo_move(const bgf :: Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
 
    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }
 
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MisèreBoard :: checkWin(char s) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool MisèreBoard :: is_win(const bgf :: Player<char>& player) const { 
    return checkWin(other(player.get_symbol()));
}

bool MisèreBoard :: is_lose(const bgf :: Player<char>& player) const {
    return checkWin(player.get_symbol());
}

bool MisèreBoard :: is_draw(const bgf :: Player<char>& player) const {
    return n_moves == 9 && !checkWin('X') && !checkWin('O');
}

vector<bgf :: Move<char>> MisèreBoard :: get_valid_moves(char symbol) const {
    vector<bgf :: Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

MisèreConsoleUI::MisèreConsoleUI() : bgf::ConsoleUI<char>(2) {}

array<shared_ptr<bgf :: Player<char>>, 2> MisèreConsoleUI :: setup_players() {
    array<shared_ptr<bgf :: Player<char>>, 2> players;
    const string labels[2] = { "Player X", "Player O" };
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        string name = prompt_player_name(labels[i]);
        bgf :: PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf :: PlayerType::AI) {
            display_message("Smart AI is not available for Misere. Using a Random player instead.");
            type = bgf :: PlayerType::RANDOM;
        }

        if (type == bgf :: PlayerType::RANDOM) {
            players[i] = make_shared<bgf :: RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<bgf :: Player<char>>(name, symbols[i], bgf :: PlayerType::HUMAN);
        }
    }
    return players;
}

optional<bgf :: Move<char>> MisèreConsoleUI :: get_human_move(const bgf :: Player<char>& player) {
    int x, y;
    cout << endl << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 2): ";

    while (true) {
        if (!(cin >> x >> y)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter two numbers (row column): ";
            continue;
        }
        if (x < 0 || x > 2 || y < 0 || y > 2) {
            cout << "Row and column must be between 0 and 2. Try again: ";
            continue;
        }
        return bgf::Move<char>(x, y, player.get_symbol());
    }
}