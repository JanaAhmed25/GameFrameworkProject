#include "NumericalBoard.h"
#include <iostream>

using namespace std;

shared_ptr<bgf::Player<int>> create_player_obj(const string& name, int symbol, int choice) {
    if (choice == 2) {
        return shared_ptr<bgf::Player<int>>(new bgf::RandomPlayer<int>(name, symbol));
    }
    return shared_ptr<bgf::Player<int>>(new bgf::Player<int>(name, symbol, bgf::PlayerType::HUMAN));
}

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {
    for (int i = 0; i < 10; i++) {
        used_numbers[i] = false;
    }
}

bool NumericalBoard::line_sums_to_15(int a, int b, int c) const {
    if (a == BLANK || b == BLANK || c == BLANK) {
        return false;
    }
    return (a + b + c == 15);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (num < 1 || num > 9 || used_numbers[num]) {
        return false;
    }

    bool odd_turn = (n_moves % 2 == 0);
    bool odd_num = (num % 2 != 0);
    if (odd_turn != odd_num) {
        return false;
    }

    board[x][y] = num;
    used_numbers[num] = true;
    n_moves++;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int num = board[x][y];
    if (num >= 1 && num <= 9) {
        used_numbers[num] = false;
    }

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; i++) {
        if (line_sums_to_15(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        if (line_sums_to_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    if (line_sums_to_15(board[0][0], board[1][1], board[2][2])) {
        return true;
    }
    if (line_sums_to_15(board[0][2], board[1][1], board[2][0])) {
        return true;
    }

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9) && !is_win(player);
}

unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return unique_ptr<bgf::Board<int>>(new NumericalBoard(*this));
}

vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;
    bool need_odd = (n_moves % 2 == 0);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                for (int num = 1; num <= 9; num++) {
                    bool is_odd = (num % 2 != 0);
                    if (!used_numbers[num] && is_odd == need_odd) {
                        moves.push_back(bgf::Move<int>(i, j, num));
                    }
                }
            }
        }
    }

    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {
}

array<shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    string name1;
    cout << "Enter Player 1 (Odd) name: ";
    cin >> name1;

    int choice1 = 1;
    cout << "Choose type for Player 1 (Odd) (1: Human, 2: Random): ";
    cin >> choice1;

    string name2;
    cout << "Enter Player 2 (Even) name: ";
    cin >> name2;

    int choice2 = 1;
    cout << "Choose type for Player 2 (Even) (1: Human, 2: Random): ";
    cin >> choice2;

    shared_ptr<bgf::Player<int>> p1 = create_player_obj(name1, 1, choice1);
    shared_ptr<bgf::Player<int>> p2 = create_player_obj(name2, 2, choice2);
    return {p1, p2};
}

optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    cout << "\n" << player.get_name() << " ("
         << (player.get_symbol() == 1 ? "Odd: 1,3,5,7,9" : "Even: 2,4,6,8")
         << "), enter x, y (0 to 2) and number: ";

    cin >> x >> y >> num;
    while (x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9) {
        cout << "Invalid input. Please enter x, y (0-2) and a number (1-9): ";
        cin >> x >> y >> num;
    }

    return bgf::Move<int>(x, y, num);
}