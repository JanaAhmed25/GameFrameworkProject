#include "MemoryXO_Game.h"


MemoryXOBoard::MemoryXOBoard() : bgf::Board<char>(3, 3, BLANK) {}
bool MemoryXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MemoryXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    return false;
}

bool MemoryXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

unique_ptr<bgf::Board<char>> MemoryXOBoard::clone() const {
    return std::make_unique<MemoryXOBoard>(*this);
}

vector<bgf::Move<char>> MemoryXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

vector<vector<char>> MemoryXOBoard::get_display_matrix() const {
    auto shown = board;
    for (auto& row : shown)
        for (auto& c : row)
            if (c != BLANK) c = HIDDEN;
    return shown;
}