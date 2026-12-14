#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
private:
    static const int ROWS = 3;
    static const int COLS = 3;
    static const char BLANK = ' ';

    int moves_count = 0;
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);

public:
    WordBoard();

    char get_cell(int r, int c) const;
    void set_cell(int r, int c, char ch);
    bool is_valid_word(const std::string& word) const;
    bool has_winning_word() const;
    bool can_complete_word_at(int r, int c) const;
    int calc_board_score() const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordAIPlayer : public bgf::Player<char> {
public:
    WordAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};