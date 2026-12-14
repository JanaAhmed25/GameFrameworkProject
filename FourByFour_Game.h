#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& m) override;
    bool is_win(const bgf::Player<char>& p) const override;
    bool is_draw(const bgf::Player<char>& p) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char s) const override;
};

class FourByFourUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& pl) override;
};