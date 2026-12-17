#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int s_score = 0;
    int u_score = 0;

    int count_sus_through(int x, int y) const;
    int score_for(char symbol) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    int score_difference(char symbol) const;
    int get_s_score() const { return s_score; }
    int get_u_score() const { return u_score; }

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(SUSBoard& sim_board, bool is_maximizing, int alpha, int beta) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};