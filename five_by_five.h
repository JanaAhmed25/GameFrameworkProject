#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FiveByFiveBoard : public bgf::Board<char> {
private:
    static const int ROWS = 5;
    static const int COLS = 5;
    static const int MAX_MOVES = 24;
    static const char BLANK = ' ';

    int moves_count = 0;

    int count_three_in_a_row(char symbol) const;

public:
    FiveByFiveBoard();

    char get_cell(int r, int c) const;
    void set_cell(int r, int c, char ch);
    int get_three_in_a_row_count(char symbol) const;
    int calc_score(char symbol) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FiveByFiveAIPlayer : public bgf::Player<char> {
public:
    FiveByFiveAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};