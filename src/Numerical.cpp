#include "../include/Numerical.h"

// =========== Board ===========
NumerBoard::NumerBoard() : Board<int>(3, 3, BLANK){}

bool NumerBoard::update_board(const Move<int>& move){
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

bool NumerBoard::undo_move(const Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumerBoard::is_win(const Player<int>& player) const {
    int s = player.get_symbol();

    for (int i = 0; i < 3; ++i){
        if ((board[i][0] + board[i][1] + board[i][2] == 15) ||
            (board[0][i] + board[1][i] + board[2][i] == 15)){
                return true;
            }
    }

    return (board[0][0] + board[1][1] + board[2][2] == 15) ||
            (board[0][2] + board[1][1] + board[2][0] == 15);
}

bool NumerBoard::is_draw(const Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

unique_ptr<Board<int>> NumerBoard::clone() const {
    return make_unique<NumerBoard>(*this);
}

vector<Move<int>> NumerBoard::get_valid_moves(int symbol) const {
    vector<Move<int>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i){
        for (int j = 0; j < columns; ++j){
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// =========== Players ===========
// NumerMinimaxPlayer::NumerMinimaxPlayer(string name, int symbol) 
//     : Player<int>(move(name), symbol, PlayerType::AI) {
// }
// int NumerMinimaxPlayer::opponent_symbol() {

// }


// =========== NumerConsolUI ===========
