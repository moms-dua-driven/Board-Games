#pragma once

#include "InfinityXO.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>


using namespace bgf;
using namespace std;


InfintyXOBoard::InfintyXOBoard() : Board(3, 3, BLANK) {}

bool InfintyXOBoard::update_board(const Move<char>& move)
{

    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {return false;}

    MoveHistory record;
    if (symbol == 'X' && xMoves.size() == 3)
    {
        record.old_position = xMoves.front();
        board[xMoves.front().first][xMoves.front().second] = BLANK;
        xMoves.pop();
        --n_moves;
    }

    if (symbol == 'O' && oMoves.size() == 3)
    {
        record.old_position = oMoves.front();
        board[oMoves.front().first][oMoves.front().second] = BLANK;
        oMoves.pop();
        --n_moves;
    }

    board[x][y] = symbol;

    if (symbol == 'X') {xMoves.emplace(x, y);}
    else {oMoves.emplace(x, y);}

    ++n_moves;
    history.push(record);

    return true;

}


bool InfintyXOBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != symbol || history.empty()) {return false;}
    MoveHistory record =history.back();
    if (record.x != x || record.y != y || record.symbol != symbol){return false;}//check if history.back() have the complete info

    // Remove the newest history record
    for (int i = 0; i < history.size()- 1; ++i)//rotating the
    {
        history.push(history.front());
        history.pop();
    }

    history.pop();

    // Remove the newly placed mark
    board[x][y] = BLANK;
    --n_moves;

    queue<pair<int, int>>* moves =(symbol == 'X') ? &xMoves : &oMoves;

    // Remove the newest position from the player's queue
    int qSize = moves->size();

    for (int i = 0; i < qSize - 1; ++i)
    {
        moves->push(moves->front());
        moves->pop();
    }

    if (!moves->empty()) {
        moves->pop();
    }

    // Restore the removed old mark, if there was one
    if (record.removed)
    {
        auto old = record.old_position;

        board[old.first][old.second] = symbol;

        queue<pair<int, int>> restored;
        restored.push(old);

        while (!moves->empty())
        {
            restored.push(moves->front());
            moves->pop();
        }

        moves->swap(restored);
    }

    return true;

}


//-------------------------------

bool InfintyXOBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfintyXOBoard::is_draw(const Player<char>& player) const {
    return false;   //n_moves == 9 && !is_win(player);
}

unique_ptr<Board<char>> InfintyXOBoard::clone() const {
    return make_unique<InfintyXOBoard>(*this);
}

vector<Move<char>> InfintyXOBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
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


constexpr int MAX_DEPTH = 6;
InfintyXOMinimaxPlayer::InfintyXOMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char InfintyXOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int InfintyXOMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >=MAX_DEPTH) return 0;

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

optional<Move<char>> InfintyXOMinimaxPlayer::choose_move() {
    const Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}



InfintyXOConsoleUI::InfintyXOConsoleUI()
    : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> InfintyXOConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<InfintyXOMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<Move<char>> InfintyXOConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return Move<char>(x, y, player.get_symbol());
}
