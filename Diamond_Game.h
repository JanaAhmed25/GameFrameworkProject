#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

using namespace std;

class DiamondBoard : public bgf :: Board<char> {
public:
    static const int  size = 7;
    static const int  radius = 3;
    static const int  totalCells = 25;
    static const char BLANK = '.';
    static const char INVALID = ' ';

    static bool isPlayable(int x, int y);
    static array<int, 4> longestRuns(const vector<vector<char>>& grid, char symbol);

    DiamondBoard();

    bool update_board(const bgf :: Move<char>& move) override;
    bool undo_move(const bgf :: Move<char>& move) override;
    bool is_win(const bgf :: Player<char>& player) const override;
    bool is_draw(const bgf :: Player<char>& player) const override;

    vector<bgf :: Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondConsoleUI : public bgf :: ConsoleUI<char> {
public:
    DiamondConsoleUI();
 
    array<shared_ptr<bgf :: Player<char>>, 2> setup_players() override;
    optional<bgf :: Move<char>> get_human_move(const bgf :: Player<char>& player) override;
};