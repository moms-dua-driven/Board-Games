#pragma once

#include "BoardGame_Framework.h"

using namespace std;

using namespace bgf;

class khamsa_board : public Board<char> {

private:

    static const char blank = ' ';

public:

    khamsa_board();

    bool update_board(const Move<char>& move) override;

    bool undo_move(const Move<char>& move) override;

    bool is_win(const Player<char>& player) const override;

    bool is_lose(const Player<char>& player) const override;

    bool is_draw(const Player<char>& player) const override;

    unique_ptr<Board<char>> clone() const override;

    vector<Move<char>> get_valid_moves(char symbol) const override;

};




class khamsa_MinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int max_depth, int alpha, int beta, bool is_maximizing) const;

public:
    khamsa_MinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};






class khamsa_consoleUI : public ConsoleUI<char> {

public:
    khamsa_consoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;

    optional<Move<char>> get_human_move(const Player<char>& player) override;

};
