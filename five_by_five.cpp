#include "five_by_five.h"
#include <iostream>
using namespace std;

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(ROWS, COLS) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            board[r][c] = BLANK;
        }
    }
    moves_count = 0;
    n_moves = 0;
}

char FiveByFiveBoard::get_cell(int r, int c) const {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) {
        return BLANK;
    }
    return board[r][c];
}

void FiveByFiveBoard::set_cell(int r, int c, char ch) {
    if (r >= 0 && r < ROWS && c >= 0 && c < COLS) {
        board[r][c] = ch;
    }
}

int FiveByFiveBoard::get_three_in_a_row_count(char symbol) const {
    return count_three_in_a_row(symbol);
}

int FiveByFiveBoard::calc_score(char symbol) const {
    int total = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c <= COLS - 3; c++) {
            int mine = 0;
            int empty = 0;
            for (int k = 0; k < 3; k++) {
                if (board[r][c + k] == symbol) mine++;
                else if (board[r][c + k] == BLANK) empty++;
            }
            if (mine == 3) total += 100;
            else if (mine == 2 && empty == 1) total += 15;
        }
    }

    for (int c = 0; c < COLS; c++) {
        for (int r = 0; r <= ROWS - 3; r++) {
            int mine = 0;
            int empty = 0;
            for (int k = 0; k < 3; k++) {
                if (board[r + k][c] == symbol) mine++;
                else if (board[r + k][c] == BLANK) empty++;
            }
            if (mine == 3) total += 100;
            else if (mine == 2 && empty == 1) total += 15;
        }
    }

    for (int r = 0; r <= ROWS - 3; r++) {
        for (int c = 0; c <= COLS - 3; c++) {
            int mine = 0;
            int empty = 0;
            for (int k = 0; k < 3; k++) {
                if (board[r + k][c + k] == symbol) mine++;
                else if (board[r + k][c + k] == BLANK) empty++;
            }
            if (mine == 3) total += 100;
            else if (mine == 2 && empty == 1) total += 15;
        }
    }

    for (int r = 0; r <= ROWS - 3; r++) {
        for (int c = 2; c < COLS; c++) {
            int mine = 0;
            int empty = 0;
            for (int k = 0; k < 3; k++) {
                if (board[r + k][c - k] == symbol) mine++;
                else if (board[r + k][c - k] == BLANK) empty++;
            }
            if (mine == 3) total += 100;
            else if (mine == 2 && empty == 1) total += 15;
        }
    }

    return total;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char symbol = move.get_symbol();

    if (moves_count >= MAX_MOVES) return false;
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;
    if (board[r][c] != BLANK) return false;

    board[r][c] = symbol;
    moves_count++;
    n_moves = moves_count;
    return true;
}

int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    int count = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c <= COLS - 3; c++) {
            if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol) {
                count++;
            }
        }
    }

    for (int c = 0; c < COLS; c++) {
        for (int r = 0; r <= ROWS - 3; r++) {
            if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol) {
                count++;
            }
        }
    }

    for (int r = 0; r <= ROWS - 3; r++) {
        for (int c = 0; c <= COLS - 3; c++) {
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol) {
                count++;
            }
        }
    }

    for (int r = 0; r <= ROWS - 3; r++) {
        for (int c = 2; c < COLS; c++) {
            if (board[r][c] == symbol && board[r + 1][c - 1] == symbol && board[r + 2][c - 2] == symbol) {
                count++;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (moves_count < MAX_MOVES) return false;
    char my_symbol = player.get_symbol();
    char opp_symbol = (my_symbol == 'X') ? 'O' : 'X';
    return count_three_in_a_row(my_symbol) > count_three_in_a_row(opp_symbol);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (moves_count < MAX_MOVES) return false;
    char my_symbol = player.get_symbol();
    char opp_symbol = (my_symbol == 'X') ? 'O' : 'X';
    return count_three_in_a_row(my_symbol) < count_three_in_a_row(opp_symbol);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (moves_count < MAX_MOVES) return false;
    return count_three_in_a_row('X') == count_three_in_a_row('O');
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (moves_count >= MAX_MOVES) return moves;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == BLANK) {
                moves.push_back(bgf::Move<char>(r, c, symbol));
            }
        }
    }
    return moves;
}

FiveByFiveAIPlayer::FiveByFiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move() {
    const bgf::Board<char>* base_ptr = get_board_ptr();
    if (!base_ptr) return std::nullopt;

    FiveByFiveBoard* fboard = (FiveByFiveBoard*)base_ptr;
    std::vector<bgf::Move<char>> valid_moves = fboard->get_valid_moves(symbol);
    if (valid_moves.empty()) return std::nullopt;

    char opp = (symbol == 'X') ? 'O' : 'X';
    int best_score = -1000000;
    bgf::Move<char> best_move = valid_moves[0];

    for (int i = 0; i < (int)valid_moves.size(); i++) {
        int r = valid_moves[i].get_x();
        int c = valid_moves[i].get_y();

        int my_before = fboard->calc_score(symbol);
        int opp_before = fboard->calc_score(opp);

        fboard->set_cell(r, c, symbol);
        int my_after = fboard->calc_score(symbol);
        fboard->set_cell(r, c, ' ');

        fboard->set_cell(r, c, opp);
        int opp_after = fboard->calc_score(opp);
        fboard->set_cell(r, c, ' ');

        int score = (my_after - my_before) + (opp_after - opp_before);
        if (score > best_score) {
            best_score = score;
            best_move = valid_moves[i];
        }
    }

    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    string name1, name2;
    int type1, type2;

    cout << "Enter Player 1 (X) name: ";
    cin >> name1;
    cout << "Choose Player 1 type (1 = Human, 2 = Random Computer, 3 = Smart AI): ";
    cin >> type1;

    if (type1 == 2) {
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    } else if (type1 == 3) {
        players[0] = std::make_shared<FiveByFiveAIPlayer>(name1, 'X');
    } else {
        players[0] = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    }

    cout << "Enter Player 2 (O) name: ";
    cin >> name2;
    cout << "Choose Player 2 type (1 = Human, 2 = Random Computer, 3 = Smart AI): ";
    cin >> type2;

    if (type2 == 2) {
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    } else if (type2 == 3) {
        players[1] = std::make_shared<FiveByFiveAIPlayer>(name2, 'O');
    } else {
        players[1] = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    }

    return players;
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 4): ";
    if (!(cin >> r >> c)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}