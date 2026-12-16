#include "DiamondXO.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace {
constexpr int MAX_DEPTH = 3;
}

// ==================== DiamondXOBoard ====================

DiamondXOBoard::DiamondXOBoard()
    : bgf::Board<char>(7, 7, BLANK) {
    // Block the outer triangles so only a diamond shape is playable.
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_playable(r, c)) {
                board[r][c] = BLOCKED;
            }
        }
    }
}

bool DiamondXOBoard::is_playable(int x, int y) const {
    // Diamond mask on 7x7: center is (3,3), playable when Manhattan distance <= 3.
    return std::abs(x - 3) + std::abs(y - 3) <= 3;
}

bool DiamondXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] == BLOCKED) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

static int count_in_direction(const std::vector<std::vector<char>>& board,
                              int rows, int cols,
                              int r, int c, int dr, int dc, char symbol) {
    int count = 0;
    int nr = r;
    int nc = c;
    while (nr >= 0 && nr < rows && nc >= 0 && nc < cols && board[nr][nc] == symbol) {
        ++count;
        nr += dr;
        nc += dc;
    }
    return count;
}

static bool has_line_of_length(const std::vector<std::vector<char>>& board,
                               int rows, int cols,
                               char symbol, int needed, int dr, int dc) {
    // Check every cell as a possible start of a contiguous line.
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (board[r][c] != symbol) continue;

            // Make sure this is the start of the line (previous cell is not same symbol).
            int pr = r - dr;
            int pc = c - dc;
            if (pr >= 0 && pr < rows && pc >= 0 && pc < cols && board[pr][pc] == symbol) {
                continue;
            }

            int len = count_in_direction(board, rows, cols, r, c, dr, dc, symbol);
            if (len >= needed) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondXOBoard::has_three_in_a_row(char symbol) const {
    // 4 directions: horizontal, vertical, diagonal down-right, diagonal up-right
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {-1, 1}};
    for (auto& d : dirs) {
        if (has_line_of_length(board, rows, columns, symbol, 3, d[0], d[1])) {
            return true;
        }
    }
    return false;
}

bool DiamondXOBoard::has_four_in_a_row(char symbol) const {
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {-1, 1}};
    for (auto& d : dirs) {
        if (has_line_of_length(board, rows, columns, symbol, 4, d[0], d[1])) {
            return true;
        }
    }
    return false;
}

bool DiamondXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Win = a line of 3 and a line of 4 at the same time, in different directions.
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {-1, 1}};

    bool has3[4] = {false, false, false, false};
    bool has4[4] = {false, false, false, false};

    for (int i = 0; i < 4; ++i) {
        has3[i] = has_line_of_length(board, rows, columns, s, 3, dirs[i][0], dirs[i][1]);
        has4[i] = has_line_of_length(board, rows, columns, s, 4, dirs[i][0], dirs[i][1]);
    }

    for (int i = 0; i < 4; ++i) {
        if (!has4[i]) continue;
        for (int j = 0; j < 4; ++j) {
            if (i == j) continue;
            if (has3[j]) {
                return true; // 4 in direction i, 3 in different direction j
            }
        }
    }

    return false;
}

bool DiamondXOBoard::is_draw(const bgf::Player<char>& player) const {
    // 25 playable cells in a 7x7 diamond.
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondXOBoard::clone() const {
    return std::make_unique<DiamondXOBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondXOMinimaxPlayer ====================

DiamondXOMinimaxPlayer::DiamondXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondXOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondXOMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing,
                                    int alpha, int beta) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return 0; // depth limit to keep it fast/simple

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, false, alpha, beta);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, true, alpha, beta);
            sim_board.undo_move(move);
            best_score = std::min(best_score, score);
            beta = std::min(beta, score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> DiamondXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, alpha, beta);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, score);
    }

    return best_move;
}

// ==================== DiamondXOConsoleUI ====================

DiamondXOConsoleUI::DiamondXOConsoleUI()
    : bgf::ConsoleUI<char>(4) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 6): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
