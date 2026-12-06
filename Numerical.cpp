#include "Numerical.h"
#include <vector>
#include <algorithm>



vector<int> ODD{};
vector<int> EVEN{};

vector<int> AI_ODD{1,3,5,7,9};
vector<int> AI_EVEN{2,4,6,8};


// =========== Board ===========
NumerBoard::NumerBoard() : Board<int>(3, 3, BLANK){

    /***********************************/

    ODD.clear();
    EVEN.clear();
    AI_ODD  = {1, 3, 5, 7, 9};
    AI_EVEN = {2, 4, 6, 8};

    /***********************************/

}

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

    /********************************************************/

    if(symbol == 'O'){

        moves.reserve(9*AI_ODD.size() - n_moves);

        for (int i = 0; i < rows; ++i){
            for (int j = 0; j < columns; ++j){

                for(int k:AI_ODD){

                    if (board[i][j] == BLANK) {

                        moves.emplace_back(i, j, k);

                    }

                }
                
            }
        }

    }else if(symbol == 'E'){

        moves.reserve(9*AI_EVEN.size() - n_moves);

        for (int i = 0; i < rows; ++i){
            for (int j = 0; j < columns; ++j){

                for(int k:AI_EVEN){

                    if (board[i][j] == BLANK) {

                        moves.emplace_back(i, j, k);

                    }

                }
                
            }
        }

    }
    /**********************************************/



    // moves.reserve(9 - n_moves);

    // for (int i = 0; i < rows; ++i){
    //     for (int j = 0; j < columns; ++j){
    //         if (board[i][j] == BLANK) {
    //             moves.emplace_back(i, j, symbol);
    //         }
    //     }
    // }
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
    Move<int> chosen = moves[best_index];

    
    vector<int>& mine = (symbol == 'O') ? AI_ODD : AI_EVEN;
    mine.erase(std::remove(mine.begin(), mine.end(), chosen.get_symbol()), mine.end());

    return chosen;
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

    int x,y;

    int num;

    cout << "\n" << player.get_name() << " enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2 || (player.get_board_ptr() -> get_cell(x,y))) {
        
        cin.ignore();
        
        cout << "Invalid input. Please enter two numbers between 0 and 2 and no thing put in this cell: ";
    }

    

    if(player.get_symbol() == 'O'){

        cout << "Enter an ODD number from 1 to 9 and you didn't choose it before: ";
        cin.ignore();
        cin.clear(); 
        while(!(cin >> num) || num > 9 || num < 1 || num % 2 == 0 || (ranges::find(ODD, num) != ODD.end())){

            cin.ignore();

            cin.clear();

            cout << "Enter an ODD number from 1 to 9 and you didn't choose it before: ";

        }

        ODD.push_back(num);

    }

    if(player.get_symbol() == 'E'){

        cout << "Enter an even number from 2 to 8 and you didn't choose it before: ";

        cin.clear();

        while(!(cin >> num) || num < 2 || num > 8 || num % 2 != 0 || (ranges::find(EVEN, num) != EVEN.end())){

            cin.clear();

            cin.ignore();

            cout << "Enter an even number from 2 to 8 and you didn't choose it before: ";

        }

        EVEN.push_back(num);

    }

    

    return Move<int>(x, y, num);
    
}