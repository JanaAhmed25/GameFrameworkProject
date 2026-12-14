#include "word_tic_tac.h"
#include <fstream>
#include <iostream>
using namespace std;

static char to_upper_letter(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        return char(ch - 'a' + 'A');
    }
    return ch;
}

static bool is_english_letter(char ch) {
    char up = to_upper_letter(ch);
    return (up >= 'A' && up <= 'Z');
}

WordBoard::WordBoard() : bgf::Board<char>(ROWS, COLS) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            board[r][c] = BLANK;
        }
    }
    moves_count = 0;
    load_dictionary("dic.txt");
    if (dictionary.empty()) {
        load_dictionary("../dic.txt");
    }
}

void WordBoard::load_dictionary(const string& filename) {
    ifstream file(filename);
    string word;

    while (file >> word) {
        string clean = "";
        for (int i = 0; i < (int)word.size(); i++) {
            if (is_english_letter(word[i])) {
                clean += to_upper_letter(word[i]);
            }
        }
        if (clean.size() == 3) {
            dictionary.insert(clean);
        }
    }
}

char WordBoard::get_cell(int r, int c) const {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) {
        return BLANK;
    }
    return board[r][c];
}

void WordBoard::set_cell(int r, int c, char ch) {
    if (r >= 0 && r < ROWS && c >= 0 && c < COLS) {
        board[r][c] = ch;
    }
}

bool WordBoard::is_valid_word(const string& word) const {
    if (word.size() != 3) return false;
    for (int i = 0; i < 3; i++) {
        if (!is_english_letter(word[i])) return false;
    }
    return dictionary.find(word) != dictionary.end();
}

bool WordBoard::has_winning_word() const {
    for (int r = 0; r < ROWS; r++) {
        string line = "";
        line += board[r][0];
        line += board[r][1];
        line += board[r][2];
        if (is_valid_word(line)) return true;
    }

    for (int c = 0; c < COLS; c++) {
        string line = "";
        line += board[0][c];
        line += board[1][c];
        line += board[2][c];
        if (is_valid_word(line)) return true;
    }

    string diag1 = "";
    diag1 += board[0][0];
    diag1 += board[1][1];
    diag1 += board[2][2];
    if (is_valid_word(diag1)) return true;

    string diag2 = "";
    diag2 += board[0][2];
    diag2 += board[1][1];
    diag2 += board[2][0];
    if (is_valid_word(diag2)) return true;

    return false;
}

bool WordBoard::can_complete_word_at(int r, int c) const {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS || board[r][c] != BLANK) {
        return false;
    }

    WordBoard* self = (WordBoard*)this;
    for (char ch = 'A'; ch <= 'Z'; ch++) {
        self->set_cell(r, c, ch);
        bool wins = self->has_winning_word();
        self->set_cell(r, c, BLANK);
        if (wins) return true;
    }
    return false;
}

int WordBoard::calc_board_score() const {
    if (has_winning_word()) {
        return 1000;
    }

    int score = 0;
    string lines[8];

    for (int r = 0; r < 3; r++) {
        lines[r] = "";
        lines[r] += board[r][0];
        lines[r] += board[r][1];
        lines[r] += board[r][2];
    }
    for (int c = 0; c < 3; c++) {
        lines[3 + c] = "";
        lines[3 + c] += board[0][c];
        lines[3 + c] += board[1][c];
        lines[3 + c] += board[2][c];
    }
    lines[6] = "";
    lines[6] += board[0][0];
    lines[6] += board[1][1];
    lines[6] += board[2][2];

    lines[7] = "";
    lines[7] += board[0][2];
    lines[7] += board[1][1];
    lines[7] += board[2][0];

    for (int i = 0; i < 8; i++) {
        int best_match = 0;
        for (const string& word : dictionary) {
            bool ok = true;
            int matched = 0;
            for (int p = 0; p < 3; p++) {
                if (lines[i][p] != BLANK) {
                    if (lines[i][p] == word[p]) matched++;
                    else {
                        ok = false;
                        break;
                    }
                }
            }
            if (ok && matched > best_match) {
                best_match = matched;
            }
        }
        score += best_match * 10;
    }

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (board[r][c] == BLANK && can_complete_word_at(r, c)) {
                score -= 200;
            }
        }
    }

    return score;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char ch = move.get_symbol();

    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return false;
    if (board[r][c] != BLANK) return false;
    if (!is_english_letter(ch)) return false;

    board[r][c] = to_upper_letter(ch);
    moves_count++;
    n_moves = moves_count;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    return has_winning_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    if (has_winning_word()) return false;
    return moves_count >= ROWS * COLS;
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ch++) {
                    moves.push_back(bgf::Move<char>(r, c, ch));
                }
            }
        }
    }
    return moves;
}

WordAIPlayer::WordAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    const bgf::Board<char>* base_ptr = get_board_ptr();
    if (!base_ptr) return std::nullopt;

    WordBoard* wboard = (WordBoard*)base_ptr;
    int best_score = -1000000;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (wboard->get_cell(r, c) == ' ') {
                for (char ch = 'A'; ch <= 'Z'; ch++) {
                    bgf::Move<char> candidate(r, c, ch);

                    wboard->set_cell(r, c, ch);
                    int score = wboard->calc_board_score();
                    wboard->set_cell(r, c, ' ');

                    if (!best_move || score > best_score) {
                        best_score = score;
                        best_move = candidate;
                    }
                }
            }
        }
    }

    return best_move;
}

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    string name1, name2;
    int type1, type2;

    cout << "Enter Player 1 name: ";
    cin >> name1;
    cout << "Choose Player 1 type (1 = Human, 2 = Random Computer, 3 = Smart AI): ";
    cin >> type1;

    if (type1 == 2) {
        players[0] = std::make_shared<bgf::RandomPlayer<char>>(name1, 'A');
    } else if (type1 == 3) {
        players[0] = std::make_shared<WordAIPlayer>(name1, 'A');
    } else {
        players[0] = std::make_shared<bgf::Player<char>>(name1, 'A', bgf::PlayerType::HUMAN);
    }

    cout << "Enter Player 2 name: ";
    cin >> name2;
    cout << "Choose Player 2 type (1 = Human, 2 = Random Computer, 3 = Smart AI): ";
    cin >> type2;

    if (type2 == 2) {
        players[1] = std::make_shared<bgf::RandomPlayer<char>>(name2, 'A');
    } else if (type2 == 3) {
        players[1] = std::make_shared<WordAIPlayer>(name2, 'A');
    } else {
        players[1] = std::make_shared<bgf::Player<char>>(name2, 'A', bgf::PlayerType::HUMAN);
    }

    return players;
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    char letter;
    cout << player.get_name() << ", enter row, column (0 to 2), and a letter: ";
    if (!(cin >> r >> c >> letter)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, to_upper_letter(letter));
}