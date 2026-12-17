#include "fourXfour.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>

using namespace bgf;
using namespace std;


fourXfourBoard::fourXfourBoard() : Board(4, 4, BLANK) {
    board[0][1] = 'X';
    xMoves.push_back({ 0,1 });
    board[0][3] = 'X';
    xMoves.push_back({ 0,3 });
    board[3][0] = 'X';
    xMoves.push_back({ 3,0 });
    board[3][2] = 'X';
    xMoves.push_back({ 3,2 });

    board[0][0] = 'O';
    oMoves.push_back({ 0, 0 });
    board[0][2] = 'O';
    oMoves.push_back({ 0,2 });
    board[3][1] = 'O';
    oMoves.push_back({ 3,1 });
    board[3][3] = 'O';
    oMoves.push_back({ 3,3 });

}

bool fourXfourBoard::update_board(const Move<char>& move)
{
    if (!move.has_origin())
        return false;

    if (!move.has_origin())
    {
        return false;
    }

    int old_x = move.get_from_x().value();
    int old_y = move.get_from_y().value();
    int new_x = move.get_x();
    int new_y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(new_x, new_y) || board[new_x][new_y] != BLANK) {
        return false;
    }

    if (!in_bounds(old_x, old_y) || board[old_x][old_y] != symbol) {
        return false;
    }
    vector<pair<int, int>>& moves = (symbol == 'X') ? xMoves : oMoves;

    bool isFound = false;


    for (auto& mov : moves)
    {
        if (mov.first == old_x && mov.second == old_y)
        {
            mov.first = new_x;
            mov.second = new_y;
            isFound = true;
            break;
        }
    }

    if (!isFound)
    {
        return false;
    }

    board[old_x][old_y] = BLANK;

    board[new_x][new_y] = symbol;

    history.push_back(move);


    return true;

}


bool fourXfourBoard::undo_move(const Move<char>& move) {

    if (history.empty())
    {
        return false;
    }
    Move<char> lastMove = history.back();

    int old_x = lastMove.get_from_x().value();
    int old_y = lastMove.get_from_y().value();
    int new_x = lastMove.get_x();
    int new_y = lastMove.get_y();

    char symbol = lastMove.get_symbol();

    board[old_x][old_y] = symbol;
    board[new_x][new_y] = BLANK;

    vector<pair<int, int>>& moves = (symbol == 'X') ? xMoves : oMoves;

    for (auto& mov : moves)
    {
        if (mov.first == new_x && mov.second == new_y)
        {
            mov.first = old_x;
            mov.second = old_y;
            break;
        }
    }

    history.pop_back();


    return true;
}


//-------------------------------

bool fourXfourBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            if ((board[i][j] == s && board[i][j + 1] == s && board[i][j + 2] == s) ||
                (board[j][i] == s && board[j + 1][i] == s && board[j + 2][i] == s))
            {
                return true;
            }
        }
    }

    for (int i = 0; i < 2; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            if ((board[i][j] == s && board[i + 1][j + 1] == s && board[i + 2][j + 2] == s) ||
                (board[i][j + 2] == s && board[i + 1][j + 1] == s && board[i + 2][j] == s))
                return true;
        }
    }
    return false;
}

bool fourXfourBoard::is_draw(const Player<char>& player) const {
    const char opponent = player.get_symbol() == 'X' ? 'O' : 'X';
    return get_valid_moves(player.get_symbol()).empty() ||
           get_valid_moves(opponent).empty();
}

unique_ptr<Board<char>> fourXfourBoard::clone() const {
    return make_unique<fourXfourBoard>(*this);
}

vector<Move<char>> fourXfourBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> valid_moves;

    const vector<pair<int, int>>& moves = (symbol == 'X') ? xMoves : oMoves;

    for (const auto& pos : moves)
    {
        int old_x = pos.first;
        int old_y = pos.second;

        for (int i = 0; i < 4; i++)
        {
            for (int j = 0; j < 4; j++)
            {
                if (board[i][j] == BLANK)
                {
                    if (abs(i - old_x) + abs(j - old_y) == 1)
                    {
                        valid_moves.emplace_back(i, j, symbol, old_x, old_y);
                    }
                }

            }
        }
    }

    return valid_moves;
}



fourXfourMinimaxPlayer::fourXfourMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char fourXfourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int fourXfourMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth == 5) return false;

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

optional<Move<char>> fourXfourMinimaxPlayer::choose_move() {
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



fourXfourConsoleUI::fourXfourConsoleUI()
    : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> fourXfourConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<fourXfourMinimaxPlayer>(name, symbol);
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

optional<Move<char>> fourXfourConsoleUI::get_human_move(const Player<char>& player) {
    int old_x, old_y;



    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter the old position and the new position (x1 y1 x2 y2): ";

    while (!(cin >> old_x >> old_y >> x >> y) ||
        (old_x < 0 || old_x > 3 || old_y < 0 || old_y > 3 ||
            x < 0 || x > 3 || y < 0 || y > 3) || (abs(x - old_x) + abs(y - old_y) != 1)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }

    return Move<char>(x, y, player.get_symbol(), old_x, old_y);
}
