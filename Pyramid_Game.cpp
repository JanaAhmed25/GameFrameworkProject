#include "Pyramid_Game.h"

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, '#') {
    board[0][2] = ' ';
    for (int c = 1; c <= 3; ++c) board[1][c] = ' ';
    for (int c = 0; c <= 4; ++c) board[2][c] = ' ';
}

bool PyramidBoard::update_board(const bgf::Move<char>& m) {
    int x = m.get_x(), y = m.get_y();
    if (!in_bounds(x, y) || board[x][y] != ' ') return false;
    board[x][y] = m.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& p) const {
    char s = p.get_symbol();
    int L[7][6] = {
        {2,0, 2,1, 2,2}, {2,1, 2,2, 2,3}, {2,2, 2,3, 2,4},
        {1,1, 1,2, 1,3}, {0,2, 1,2, 2,2},
        {0,2, 1,1, 2,0}, {0,2, 1,3, 2,4}
    };
    for (auto& l : L)
        if (board[l[0]][l[1]] == s && board[l[2]][l[3]] == s && board[l[4]][l[5]] == s)
            return true;
    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& p) const {
    return n_moves == 9 && !is_win(p);
}

vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char s) const {
    vector<bgf::Move<char>> v;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 5; ++c)
            if (board[r][c] == ' ') v.emplace_back(r, c, s);
    return v;
}

vector<vector<char>> PyramidBoard::get_display_matrix() const {
    auto d = board;
    for (auto& row : d)
        for (auto& c : row) if (c == '#') c = ' ';
    return d;
}

array<shared_ptr<bgf::Player<char>>, 2> PyramidUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> p;
    char sym[2] = { 'X', 'O' };
    for (int i = 0; i < 2; ++i) {
        string label = string("Player ") + sym[i];
        string name = prompt_player_name(label);
        if (prompt_player_type(label) == bgf::PlayerType::HUMAN)
            p[i] = make_shared<bgf::Player<char>>(name, sym[i], bgf::PlayerType::HUMAN);
        else
            p[i] = make_shared<bgf::RandomPlayer<char>>(name, sym[i]);
    }
    return p;
}

optional<bgf::Move<char>> PyramidUI::get_human_move(const bgf::Player<char>& pl) {
    int x, y;
    cout << pl.get_name() << ", enter row and column: ";
    if (!(cin >> x >> y)) { cin.clear(); cin.ignore(10000, '\n'); return nullopt; }
    return bgf::Move<char>(x, y, pl.get_symbol());
}