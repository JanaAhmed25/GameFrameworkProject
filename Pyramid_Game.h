#pragma once
#include "BoardGame_Framework.h"
using namespace std;

class PyramidBoard : public bgf::Board<char> {
public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& m) override;
    bool is_win(const bgf::Player<char>& p) const override;
    bool is_draw(const bgf::Player<char>& p) const override;
    vector<bgf::Move<char>> get_valid_moves(char s) const override;
    vector<vector<char>> get_display_matrix() const override;
};

class PyramidUI : public bgf::ConsoleUI<char> {
public:
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& pl) override;
};