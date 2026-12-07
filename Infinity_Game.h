#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace std;

class InfinityBoard : public bgf :: Board<char> {
    private:
    static const char BLANK = ' ';
    deque<pair<int, int>> lastMoves;
    char lastSymbol = ' ';
    bool lastMoveWin = false;

    bool checkWin(char symbol) const;
    void RemoveLastMove();

    public:
    InfinityBoard();
 
    bool update_board(const bgf :: Move<char>& move) override;
    bool is_win(const bgf :: Player<char>& player) const override;
    bool is_draw(const bgf :: Player<char>& player) const override;
    vector<bgf :: Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityConsoleUI : public bgf :: ConsoleUI<char> {
    public:
    InfinityConsoleUI();

    array<shared_ptr<bgf :: Player<char>>, 2> setup_players() override;
    optional<bgf :: Move<char>> get_human_move(const bgf :: Player<char>& player) override;
};