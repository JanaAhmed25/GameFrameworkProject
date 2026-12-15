#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>
#include <optional>
using namespace std;

class MemoryXOBoard :public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '?';

public:
    MemoryXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    vector<vector<char>> get_display_matrix() const override;
};
class MemoryXOUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& pl) override;
};