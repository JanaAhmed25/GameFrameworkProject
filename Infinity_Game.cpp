#include "Infinity_Game.h"
#include <iostream>
#include <limits>

InfinityBoard::InfinityBoard() : bgf :: Board<char>(3, 3, BLANK) {
}

bool InfinityBoard :: checkWin(char symbol) const {

    for (int i = 0; i < rows; ++i) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) {
            return true;
        }
    }

    for (int j = 0; j < columns; ++j) {
        if (board[0][j] == symbol && board[1][j] == symbol && board[2][j] == symbol) {
            return true;
        }
    }

    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) {
        return true;
    }
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) {
        return true;
    }

    return false;
}

void InfinityBoard :: RemoveLastMove() {
    pair<int, int> oldest = lastMoves.front();
    lastMoves.pop_front();
    board[oldest.first][oldest.second] = BLANK;
}

bool InfinityBoard :: update_board(const bgf :: Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();
 
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
 
    board[x][y] = symbol;
    ++n_moves;
    lastMoves.push_back({ x, y });
 
    lastSymbol = symbol;
    lastMoveWin = checkWin(symbol);
 
    if (lastMoves.size() > 6) {
        RemoveLastMove();
    }
    return true;
}

bool InfinityBoard :: is_win(const bgf :: Player<char>& player) const {
    return lastMoveWin && player.get_symbol() == lastSymbol;
}

bool InfinityBoard :: is_draw(const bgf :: Player<char>& player) const {
    return false;
}

vector<bgf :: Move<char>> InfinityBoard :: get_valid_moves(char symbol) const {
    vector<bgf :: Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

InfinityConsoleUI :: InfinityConsoleUI() : bgf :: ConsoleUI<char>(3) {
}

array<shared_ptr<bgf :: Player<char>>, 2> InfinityConsoleUI :: setup_players() {
    array<shared_ptr<bgf :: Player<char>>, 2> players;
    string labels[2] = { "Player X", "Player O" };
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        string name = prompt_player_name(labels[i]);

        cout << "Choose " << labels[i] << " type:" << endl
            << "1. Human" << endl
            << "2. Random Computer" << endl;
        int choice;
        while (!(cin >> choice) || choice < 1 || choice > 2) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize> :: max(), '\n');
            cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2) {
            players[i] = make_shared<bgf :: RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<bgf :: Player<char>>(name, symbols[i], bgf :: PlayerType :: HUMAN);
        }
    }
    return players;
}

optional<bgf :: Move<char>> InfinityConsoleUI :: get_human_move(const bgf :: Player<char>& player) {
    int x, y;
    cout << endl << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";
 
    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
 
    return bgf :: Move<char>(x, y, player.get_symbol());
}