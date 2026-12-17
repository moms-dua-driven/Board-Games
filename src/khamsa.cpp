#include "khamsa.h"

khamsa_board::khamsa_board() : Board<char>(5,5,blank){}

bool khamsa_board::update_board(const Move<char>& move){

    int x = move.get_x();

    int y = move.get_y();

    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != blank) {

        return false;

    }

    board[x][y] = sym;

    n_moves++;

    return true;

}

bool khamsa_board::undo_move(const Move<char>& move) {

    int x = move.get_x();

    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == blank) {

        return false;

    }

    board[x][y] = blank;

    n_moves--;

    return true;

}

bool khamsa_board::is_win(const Player<char>& player) const{



    if(n_moves < 24){
        return false;
    }

    char player_sym = player.get_symbol();



    int player_matches = 0;
    int enemy_matches = 0;

    for(int i = 0; i < 5; i++){

        for(int j = 0; j < 5; j++){

            if (board[i][j] == blank) {
                continue;
            }

            int matches = 0;

            if(j < 3 && board[i][j] == board[i][j+1] && board[i][j] == board[i][j+2]){
                matches++;
            }

            if(i < 3 && board[i][j] == board[i+1][j] && board[i][j] == board[i+2][j]){
                matches++;
            }

            if(i < 3 && j < 3 && board[i][j] == board[i+1][j+1] && board[i][j] == board[i+2][j+2]){
                matches++;
            }

            if(j >= 2 && i < 3 && board[i][j] == board[i+1][j-1] && board[i][j] == board[i+2][j-2]){
                matches++;
            }

            if(board[i][j] == player_sym){
                player_matches += matches;
            }else{
                enemy_matches += matches;
            }

        }

    }

    return player_matches > enemy_matches;




}

bool khamsa_board::is_lose(const Player<char>& player) const {

    char enemy_sym = (player.get_symbol() == 'X') ? 'O' : 'X';

    Player<char> enemy("enemy", enemy_sym, PlayerType::HUMAN);

    return is_win(enemy);

}

bool khamsa_board::is_draw(const Player<char>& player) const{

    return n_moves == 24 && !is_win(player) && !is_lose(player);

}

int khamsa_board::get_score(char symbol) const {
    int score = 0;
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != symbol) {
                continue;
            }

            if (column < columns - 2 &&
                board[row][column + 1] == symbol &&
                board[row][column + 2] == symbol) {
                ++score;
            }
            if (row < rows - 2 &&
                board[row + 1][column] == symbol &&
                board[row + 2][column] == symbol) {
                ++score;
            }
            if (row < rows - 2 && column < columns - 2 &&
                board[row + 1][column + 1] == symbol &&
                board[row + 2][column + 2] == symbol) {
                ++score;
            }
            if (row < rows - 2 && column >= 2 &&
                board[row + 1][column - 1] == symbol &&
                board[row + 2][column - 2] == symbol) {
                ++score;
            }
        }
    }
    return score;
}

unique_ptr<Board<char>> khamsa_board::clone() const{

    return make_unique<khamsa_board>(*this);

}

vector<Move<char>> khamsa_board::get_valid_moves(char symbol) const{

    vector<Move<char>> moves;

    moves.reserve((25 - n_moves));

    for (int i = 0; i < rows; i++) {

        for (int j = 0; j < columns; j++) {

            if (board[i][j] == blank) {


                moves.emplace_back(i, j, symbol);


            }

        }

    }

    return moves;

}




khamsa_consoleUI::khamsa_consoleUI() : ConsoleUI<char>(5){};

array<shared_ptr<Player<char>>, 2> khamsa_consoleUI::setup_players(){

    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:

            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:

            return std::make_shared<khamsa_MinimaxPlayer>(name, symbol);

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

optional<Move<char>> khamsa_consoleUI::get_human_move(const Player<char>& player){

    int x, y;

    cout << "\n" << player.get_name() << ", enter x and y (0 to 5): ";

    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {

        cin.clear();

        cin.ignore();

        cout << "Invalid input. Please enter two numbers between 0 and 2: ";

    }



    return Move<char>(x, y, player.get_symbol());

}



// ==================== khamsa_MinimaxPlayer ====================

khamsa_MinimaxPlayer::khamsa_MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char khamsa_MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// دالة تقييم تحسب فرق خطوط الـ 3 رموز المتتالية (والخطوط شبه المكتملة) في أي لحظة
int khamsa_MinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const auto& mat = sim_board.get_board_matrix();
    char my_sym = this->symbol;
    char opp_sym = opponent_symbol();
    int score = 0;

    auto eval_line = [&](char a, char b, char c) {
        int my_cnt = (a == my_sym) + (b == my_sym) + (c == my_sym);
        int opp_cnt = (a == opp_sym) + (b == opp_sym) + (c == opp_sym);

        if (my_cnt == 3) score += 100;       // خط مكتمل للـ AI
        else if (opp_cnt == 3) score -= 100; // خط مكتمل للخصم
        else if (my_cnt == 2 && opp_cnt == 0) score += 10; // خط ناقص خانة واحدة للـ AI
        else if (opp_cnt == 2 && my_cnt == 0) score -= 10; // خط ناقص خانة واحدة للخصم
    };

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (j < 3) eval_line(mat[i][j], mat[i][j + 1], mat[i][j + 2]);                 // أفقي
            if (i < 3) eval_line(mat[i][j], mat[i + 1][j], mat[i + 2][j]);                 // رأسي
            if (i < 3 && j < 3) eval_line(mat[i][j], mat[i + 1][j + 1], mat[i + 2][j + 2]); // قطر رئيسي
            if (i < 3 && j >= 2) eval_line(mat[i][j], mat[i + 1][j - 1], mat[i + 2][j - 2]); // قطر ثانوي
        }
    }
    return score;
}

int khamsa_MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int max_depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);

    if (sim_board.get_n_moves() >= 24 || depth >= max_depth) {
        return evaluate(sim_board);
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, max_depth, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break; // Alpha-Beta Pruning لتسريع البحث
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, max_depth, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> khamsa_MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // زيادة عمق البحث تدريجياً كلما قلت الخانات الفارغة ليبقى سريعاً وذكياً
    int max_depth = (sim_board->get_n_moves() < 12) ? 2 : 3;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, max_depth, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}