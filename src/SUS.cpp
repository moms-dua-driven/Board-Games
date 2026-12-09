#include "SUS.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_through(int x, int y) const {
    const auto is_sus = [](char first, char middle, char last) {
        return first == 'S' && middle == 'U' && last == 'S';
    };

    int count = 0;
    if (is_sus(board[x][0], board[x][1], board[x][2])) {
        ++count;
    }
    if (is_sus(board[0][y], board[1][y], board[2][y])) {
        ++count;
    }
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) {
        ++count;
    }
    if (x + y == 2 && is_sus(board[0][2], board[1][1], board[2][0])) {
        ++count;
    }
    return count;
}

int SUSBoard::score_for(char symbol) const {
    return symbol == 'S' ? s_score : u_score;
}

int SUSBoard::score_difference(char symbol) const {
    const char opponent = symbol == 'S' ? 'U' : 'S';
    return score_for(symbol) - score_for(opponent);
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (sym != 'S' && sym != 'U')) {
        return false;
    }

    board[x][y] = sym;
    const int points = count_sus_through(x, y);
    if (sym == 'S') {
        s_score += points;
    }
    else {
        u_score += points;
    }
    ++n_moves;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    const int points = count_sus_through(x, y);
    if (move.get_symbol() == 'S') {
        s_score -= points;
    }
    else if (move.get_symbol() == 'U') {
        u_score -= points;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    return n_moves == rows * columns &&
        score_for(player.get_symbol()) > score_for(player.get_symbol() == 'S' ? 'U' : 'S');
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    return n_moves == rows * columns &&
        score_for(player.get_symbol()) < score_for(player.get_symbol() == 'S' ? 'U' : 'S');
    }

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns &&
        score_for(player.get_symbol()) == score_for(player.get_symbol() == 'S' ? 'U' : 'S');
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);

    if (sim_board.is_win(self_probe) || sim_board.is_lose(self_probe) || sim_board.is_draw(self_probe)) {
        return sim_board.score_difference(this->symbol);
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, false, alpha, beta));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
        sim_board.update_board(move);
        best_score = std::min(best_score, minimax(sim_board, true, alpha, beta));
        sim_board.undo_move(move);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;
    auto& sus_sim_board = static_cast<SUSBoard&>(*sim_board);

    std::vector<bgf::Move<char>> candidates = sus_sim_board.get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sus_sim_board.update_board(move);
        const int score = minimax(sus_sim_board, false, alpha, beta);
        sus_sim_board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}