#pragma once
#include "BoardGame_Framework.h"
using namespace std;

class SUSBoard : public bgf::Board<char> {
    private:
        int scoreS;
        int scoreU;
        int count_sus();
    public:
        SUSBoard();
        bool update_board(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_lose(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;
        vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
    public:
    array<shared_ptr<bgf::Player<char>>,2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};