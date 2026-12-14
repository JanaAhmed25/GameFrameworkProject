#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

using namespace std;

class MisèreBoard : public bgf :: Board<char> {
private:
    static const char BLANK = ' ';
    
    bool checkWin(char symbol) const;
    static char other(char symbol) { return (symbol == 'X') ? 'O' : 'X'; }

public:
    MisèreBoard();

    bool update_board(const bgf :: Move<char>& move) override;
    bool undo_move(const bgf :: Move<char>& move) override;
    bool is_win(const bgf :: Player<char>& player) const override;
    bool is_lose(const bgf :: Player<char>& player) const override;
    bool is_draw(const bgf :: Player<char>& player) const override;

    vector<bgf :: Move<char>> get_valid_moves(char symbol) const override;
};

class MisèreConsoleUI : public bgf :: ConsoleUI<char> {
public:
    MisèreConsoleUI();

    array<shared_ptr<bgf :: Player<char>>, 2> setup_players() override;
    optional<bgf :: Move<char>> get_human_move(const bgf :: Player<char>& player) override;
};