#include "FourByFour_Game.h"
#include <cstdlib>
#include <iostream>
#include <string>

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, ' ') {
    const char top[] = "OXOX", bottom[] = "XOXO";
    for (int j = 0; j < 4; ++j) { board[0][j] = top[j]; board[3][j] = bottom[j]; }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& m) {
    if (!m.has_origin()) return false;
    int x = m.get_x(), y = m.get_y(), fx = *m.get_from_x(), fy = *m.get_from_y();
    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != m.get_symbol() || board[x][y] != ' ') return false;
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false;
    board[x][y] = m.get_symbol();
    board[fx][fy] = ' ';
    ++n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& p) const {
    char s = p.get_symbol();
    const int d[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            for (auto& v : d)
                if (in_bounds(i + 2*v[0], j + 2*v[1]) && board[i][j] == s &&
                    board[i+v[0]][j+v[1]] == s && board[i+2*v[0]][j+2*v[1]] == s)
                    return true;
    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& p) const {
    char opp = (p.get_symbol() == 'X') ? 'O' : 'X';
    return !is_win(p) && get_valid_moves(opp).empty();
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char s) const {
    std::vector<bgf::Move<char>> moves;
    const int d[4][2] = { {-1,0}, {1,0}, {0,-1}, {0,1} };
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if (board[i][j] == s)
                for (auto& v : d)
                    if (in_bounds(i + v[0], j + v[1]) && board[i+v[0]][j+v[1]] == ' ')
                        moves.emplace_back(i + v[0], j + v[1], s, i, j);
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> p;
    const char sym[2] = { 'X', 'O' };
    for (int i = 0; i < 2; ++i) {
        std::string label = std::string("Player ") + sym[i];
        std::string name = prompt_player_name(label);
        if (prompt_player_type(label) == bgf::PlayerType::HUMAN)
            p[i] = std::make_shared<bgf::Player<char>>(name, sym[i], bgf::PlayerType::HUMAN);
        else
            p[i] = std::make_shared<bgf::RandomPlayer<char>>(name, sym[i]);
    }
    return p;
}

std::optional<bgf::Move<char>> FourByFourUI::get_human_move(const bgf::Player<char>& pl) {
    int fx, fy, tx, ty;
    std::cout << pl.get_name() << ", enter from_row from_col to_row to_col: ";
    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(tx, ty, pl.get_symbol(), fx, fy);
}