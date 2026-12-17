#include "Four in a row.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {

constexpr int MAX_SEARCH_DEPTH = 8;

int score_window(const std::vector<std::vector<char>>& matrix, int row, int column,
    int row_step, int column_step, char player, char opponent) {
    int player_count = 0;
    int opponent_count = 0;
    int empty_count = 0;

    for (int i = 0; i < 4; ++i) {
        const char cell = matrix[row + i * row_step][column + i * column_step];
        if (cell == player) {
            ++player_count;
        }
        else if (cell == opponent) {
            ++opponent_count;
        }
        else {
            ++empty_count;
        }
    }

    if (player_count == 3 && empty_count == 1) return 100;
    if (player_count == 2 && empty_count == 2) return 12;
    if (opponent_count == 3 && empty_count == 1) return -120;
    if (opponent_count == 2 && empty_count == 2) return -15;
    return 0;
}

int evaluate_position(const std::vector<std::vector<char>>& matrix, char player, char opponent) {
    const int rows = static_cast<int>(matrix.size());
    const int columns = rows == 0 ? 0 : static_cast<int>(matrix[0].size());
    int score = 0;

    for (int row = 0; row < rows; ++row) {
        if (matrix[row][columns / 2] == player) score += 4;
        else if (matrix[row][columns / 2] == opponent) score -= 4;

        for (int column = 0; column < columns; ++column) {
            if (column <= columns - 4) {
                score += score_window(matrix, row, column, 0, 1, player, opponent);
            }
            if (row <= rows - 4) {
                score += score_window(matrix, row, column, 1, 0, player, opponent);
            }
            if (row <= rows - 4 && column <= columns - 4) {
                score += score_window(matrix, row, column, 1, 1, player, opponent);
            }
            if (row <= rows - 4 && column >= 3) {
                score += score_window(matrix, row, column, 1, -1, player, opponent);
            }
        }
    }

    return score;
}

}

// ==================== Connect4_Board ====================

Connect4_Board::Connect4_Board()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool Connect4_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ||(x < rows - 1 && board[x + 1][y] == BLANK)) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool Connect4_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol() ||
        (x > 0 && board[x - 1][y] != BLANK)) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool Connect4_Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (int j=0;j<3;j++) {
        for (int i = 0; i<7; i++) {//columns checker
            if (board[j][i]==s && board[j+1][i]==s && board[j+2][i]==s && board[j+3][i]==s) {
                return true;
            }
        }
    }
    for (int i=0;i<6;i++) {//rows checker
        for (int j=0;j<=columns-4;j++) {
            if (board[i][j]==s && board[i][j+1]==s && board[i][j+2]==s && board[i][j+3]==s) {
                return true;
            }
        }
    }
    // diagonal checker
    for (int i = 0; i <= 6 - 4; ++i) {
        for (int j = 0; j <= 7 - 4; ++j) {
            bool down_right = true;
            bool down_left = true;
            for (int k = 0; k < 4; ++k) {
                down_right = down_right && board[i + k][j + k] == s;
                down_left = down_left && board[i + k][j + 3 - k] == s;
            }
            if (down_right || down_left) {
                return true;
            }
        }
    }
    return false;
}

bool Connect4_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> Connect4_Board::clone() const {
    return std::make_unique<Connect4_Board>(*this);
}

std::vector<bgf::Move<char>> Connect4_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);

    const std::array<int, 7> column_order{ 3, 2, 4, 1, 5, 0, 6 };
    for (int column : column_order) {
        if (column >= columns) continue;
        for (int row = rows - 1; row >= 0; --row) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
                break;
            }
        }
    }
    return moves;
}

// ==================== Connect4_MinimaxPlayer ====================

Connect4_MinimaxPlayer::Connect4_MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char Connect4_MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int Connect4_MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    bool is_maximizing, int alpha, int beta) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000000;
    if (sim_board.is_draw(self_probe)) return 0;

    if (depth >= MAX_SEARCH_DEPTH) {
        return evaluate_position(sim_board.get_board_matrix(), this->symbol, opponent_symbol());
    }

    const char moving_symbol = is_maximizing ? this->symbol : opponent_symbol();
    const auto moves = sim_board.get_valid_moves(moving_symbol);
    if (moves.empty()) {
        return evaluate_position(sim_board.get_board_matrix(), this->symbol, opponent_symbol());
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            best_score = std::max(best_score,
                minimax(sim_board, depth + 1, false, alpha, beta));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score == std::numeric_limits<int>::min()
            ? evaluate_position(sim_board.get_board_matrix(), this->symbol, opponent_symbol())
            : best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        if (!sim_board.update_board(move)) continue;
        best_score = std::min(best_score,
            minimax(sim_board, depth + 1, true, alpha, beta));
        sim_board.undo_move(move);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score == std::numeric_limits<int>::max()
        ? evaluate_position(sim_board.get_board_matrix(), this->symbol, opponent_symbol())
        : best_score;
}

std::optional<bgf::Move<char>> Connect4_MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, 1, false, alpha, std::numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== Connect4_ConsoleUI ====================

Connect4_ConsoleUI::Connect4_ConsoleUI()
    : bgf::ConsoleUI<char>(7) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Connect4_ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<Connect4_MinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> Connect4_ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int y;
    const bgf::Board<char>* board = player.get_board_ptr();

    while (true) {
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
                  << "), enter column (0 to 6): ";

        if (!(std::cin >> y) || y < 0 || y > 6) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input.";
            continue;
        }

        if (board) {
            const auto moves = board->get_valid_moves(player.get_symbol());
            for (const auto& move : moves) {
                if (move.get_y() == y) {
                    return move;
                }
            }
            std::cout << "That column is full.";
        }
    }
}