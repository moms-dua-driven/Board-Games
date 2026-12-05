#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <optional>

using namespace bgf;
using namespace std;

class NumerBoard : public Board<int> {
    private:
    static constexpr char BLANK = ' ';
    
    public:
    NumerBoard();

    bool update_board(const Move<int>& move) override;
    bool undo_move(const Move<int>& move) override;
    bool is_win(const Player<int>& player) const override;
    bool is_draw(const Player<int>& player) const override;

    unique_ptr<Board<int>> clone() const override;
    vector<Move<int>> get_valid_moves(int symbol) const override;
};

class NumerMinimaxPlayer : public Player<int> {
private:
    int opponent_symbol();
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    NumerMinimaxPlayer(string name, int symbol);

    optional<Move<int>> choose_move() override;
};

class NumerConsolUI : public ConsoleUI<int> {
public:
    NumerConsolUI();

    array<shared_ptr<Player<int>>, 2> setup_players() override;
    optional<Move<int>> get_human_move(const Player<int>& player) override;
};