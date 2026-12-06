#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <queue>

using namespace bgf;
using namespace std;


class InfintyXOBoard : public Board<char>
{

private:

    static constexpr char BLANK = ' ';
    queue <pair<int, int>> xMoves;
    queue <pair<int, int>> oMoves;
    class MoveHistory {
        public:
        int x, y;
        char symbol;
        bool removed;
        pair<int, int> old_position;
    };

    queue<MoveHistory> history;

public:
    InfintyXOBoard();

    bool update_board(const Move<char>& move) override;
    bool undo_move(const Move<char>& move) override;
    bool is_win(const Player<char>& player) const override;
    bool is_draw(const Player<char>& player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class InfintyXOMinimaxPlayer : public Player<char> {
private:
    char opponent_symbol() const;
    int minimax(Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    InfintyXOMinimaxPlayer(std::string name, char symbol);

    std::optional<Move<char>> choose_move() override;
};

class InfintyXOConsoleUI : public ConsoleUI<char> {
public:
    InfintyXOConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char>& player) override;

};

