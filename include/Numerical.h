#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <optional>

using namespace bgf;
using namespace std;

class NumerBoard : public Board<int> {
    public:
    NumerBoard();

    bool update_board(const Move<int>& move) override;
    bool undo_move(const Move<int>& move) override;
    bool is_win(const Player<int>& player) const override;
    bool is_draw(const Player<int>& player) const override;

    unique_ptr<Board<int>> clone() const override;
    vector<Move<int>> get_valid_moves(int symbol) const override;
};

