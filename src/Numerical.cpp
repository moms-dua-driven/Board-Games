#include "Numerical.h"
#include <algorithm>
#include <iostream>
#include <limits>


// =========== Board ===========
NumerBoard::NumerBoard() : Board<int>(3, 3, BLANK){
}

bool NumerBoard::update_board(const Move<int>& move){
    int x = move.get_x();
    int y = move.get_y();
    const int value = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        value < 1 || value > 9 || std::find_if(
            board.begin(), board.end(), [value](const auto& row) {
                return std::find(row.begin(), row.end(), value) != row.end();
            }) != board.end()) {
        return false;
    }

    board[x][y] = value;
    ++n_moves;
    return true;
}

bool NumerBoard::undo_move(const Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK ||
        board[x][y] != move.get_symbol()) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumerBoard::is_win(const Player<int>& player) const {
    for (int i = 0; i < 3; ++i){
        const bool complete_row =
            board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK;
        const bool complete_column =
            board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK;
        if ((complete_row && board[i][0] + board[i][1] + board[i][2] == 15) ||
            (complete_column && board[0][i] + board[1][i] + board[2][i] == 15)) {
            return true;
        }
    }

    const bool complete_main_diagonal =
        board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK;
    const bool complete_other_diagonal =
        board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK;
    return (complete_main_diagonal &&
            board[0][0] + board[1][1] + board[2][2] == 15) ||
           (complete_other_diagonal &&
            board[0][2] + board[1][1] + board[2][0] == 15);
}

bool NumerBoard::is_draw(const Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

unique_ptr<Board<int>> NumerBoard::clone() const {
    return make_unique<NumerBoard>(*this);
}

vector<Move<int>> NumerBoard::get_valid_moves(int symbol) const {
    vector<Move<int>> moves;
    if (symbol != 'O' && symbol != 'E') {
        return moves;
    }

    const int first = symbol == 'O' ? 1 : 2;
    const int step = 2;
    for (int value = first; value <= 9; value += step) {
        const bool already_used = std::any_of(
            board.begin(), board.end(), [value](const auto& row) {
                return std::find(row.begin(), row.end(), value) != row.end();
            });
        if (already_used) continue;

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    moves.emplace_back(i, j, value);
                }
            }
        }
    }
    return moves;
}






NumerMinimaxPlayer::NumerMinimaxPlayer(string name, int symbol)
    : Player<int>(std::move(name), symbol, PlayerType::AI) {
}


int NumerMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'O') ? 'E' : 'O';
}


optional<Move<int>> NumerMinimaxPlayer::choose_move() {
    const Board<int>* real_board = get_board_ptr();
    if (!real_board) return nullopt;


    unique_ptr<Board<int>> sim = real_board->clone();
    if (!sim) return nullopt;

    vector<Move<int>> moves = sim->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    int best_score = -INF;
    size_t best_index = 0;


    for (size_t i = 0; i < moves.size(); ++i) {
        sim->update_board(moves[i]);
        int score = minimax(*sim, 1, false, -INF, INF);
        sim->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_index = i;
        }
    }
    return moves[best_index];
}


int NumerMinimaxPlayer::minimax(Board<int>& sim_board, int depth, bool is_maximizing,
                                int alpha, int beta) const {


    if (sim_board.is_win(*this)) {

        return is_maximizing ? (depth - 10) : (10 - depth);
    }
    if (sim_board.get_n_moves() == 9) return 0;
    if (depth >= MAX_DEPTH) return 0;


    int current = is_maximizing ? symbol : opponent_symbol();
    vector<Move<int>> moves = sim_board.get_valid_moves(current);
    if (moves.empty()) return 0;


    if (is_maximizing) {
        int best = -INF;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = minimax(sim_board, depth + 1, false, alpha, beta);
            sim_board.undo_move(m);

            if (score > best)  best = score;
            if (best > alpha)  alpha = best;
            if (beta <= alpha) break;
        }
        return best;
    }
    else {
        int best = INF;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            int score = minimax(sim_board, depth + 1, true, alpha, beta);
            sim_board.undo_move(m);

            if (score < best)  best = score;
            if (best < beta)   beta = best;
            if (beta <= alpha) break;
        }
        return best;
    }
}


// =====================================================================
//  PART 3: Numerical.cpp -> in NumerConsolUI::setup_players(), replace the AI case
// =====================================================================
//     case PlayerType::AI:
//         return make_shared<NumerMinimaxPlayer>(name, symbol);


// =========== NumerConsolUI ===========


NumerConsolUI::NumerConsolUI() : ConsoleUI<int>(3){
}

array<shared_ptr<Player<int>>, 2> NumerConsolUI::setup_players() {

    auto create_player = [this](const string& label, char symbol)  -> shared_ptr<Player<int>>{

        string name = prompt_player_name(label);

        PlayerType type = prompt_player_type(label);

        switch(type){

            case PlayerType::RANDOM :

              return make_shared<RandomPlayer<int>>(name, symbol);

            case PlayerType::AI :

                return make_shared<NumerMinimaxPlayer>(name, symbol);

            case PlayerType::HUMAN :

            default:

                return make_shared<bgf::Player<int>>(name,symbol,PlayerType::HUMAN);


        }
    };

     return {
        create_player("Player 1", 'O'),
        create_player("Player 2", 'E')
    };

}

optional<Move<int>> NumerConsolUI::get_human_move(const Player<int>& player){
    int x = -1;
    int y = -1;
    int number = 0;
    const auto* board = player.get_board_ptr();
    const bool is_odd_player = player.get_symbol() == 'O';

    while (true) {
        cout << "\n" << player.get_name() << " enter row and column (0 to 2): ";
        if (!(cin >> x >> y)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Enter two numbers from 0 to 2.\n";
            continue;
        }
        if (x < 0 || x > 2 || y < 0 || y > 2 ||
            !board || board->get_cell(x, y) != 0) {
            cout << "That cell is invalid or already occupied.\n";
            continue;
        }
        break;
    }

    const vector<int> allowed = is_odd_player
        ? vector<int>{1, 3, 5, 7, 9}
        : vector<int>{2, 4, 6, 8};
    while (true) {
        cout << "Choose an unused " << (is_odd_player ? "odd" : "even")
             << " number (" << (is_odd_player ? "1, 3, 5, 7, 9" : "2, 4, 6, 8")
             << "): ";
        if (!(cin >> number)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Enter a valid number.\n";
            continue;
        }
        const auto& matrix = board->get_board_matrix();
        const bool used = any_of(matrix.begin(), matrix.end(), [number](const auto& row) {
            return find(row.begin(), row.end(), number) != row.end();
        });
        if (find(allowed.begin(), allowed.end(), number) == allowed.end() || used) {
            cout << "That number is invalid or already used.\n";
            continue;
        }
        break;
    }

    return Move<int>(x, y, number);
}