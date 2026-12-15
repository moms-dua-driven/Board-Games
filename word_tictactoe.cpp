#include "word_tictactoe.h"
#include <fstream>
#include <vector>

vector<string> load(string filename) {

    vector<string> words;

    ifstream file(filename);

    string word;

    while (file >> word) {

        words.push_back(word);

    }

    file.close();

    return words;

}

vector<string> words = load("dic.txt");

word_board::word_board() : Board<char>(3, 3, blank) {


}


bool word_board::update_board(const Move<char>& move) {

	int x = move.get_x();

	int y = move.get_y();

	char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != blank) {

        return false;

    }

    board[x][y] = sym;

    n_moves++;

    return true;
};

bool word_board::undo_move(const Move<char>& move) {

    int x = move.get_x();

    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == blank) {

        return false;

    }

    board[x][y] = blank;

    n_moves--;

    return true;

};

bool word_board::is_win(const Player<char>& player) const {

    string dig1,dig2;

    
    for(int j = 0; j < 3; j++){


        for(int i = 0; i < words.size(); i++){

            dig1.push_back(board[0][0]);
            dig1.push_back(board[1][1]);
            dig1.push_back(board[2][2]);

            dig2.push_back(board[0][2]);
            dig2.push_back(board[1][1]);
            dig2.push_back(board[2][0]);

            string col = {board[0][j], board[1][j], board[2][j]};

            string row = {board[j][0], board[j][1], board[j][2]};

            if (dig1 == words[i] || dig2 == words[i] || col == words[i] || row == words[i]) {

                return true;

            }

        

            dig1.clear();
            dig2.clear();


        }


    }
    
    return false;
    

};

bool word_board::is_draw(const Player<char>& player) const {

    return n_moves == 9 && !is_win(player);

};

unique_ptr<Board<char>> word_board::clone() const {

    return make_unique<word_board>(*this);

};

vector<Move<char>> word_board::get_valid_moves(char symbol) const {

    vector<Move<char>> moves;

    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; i++) {

        for (int j = 0; j < columns; j++) {

            if (board[i][j] == blank) {

                for (char ch = 'A'; ch <= 'Z'; ch++) {
                    moves.emplace_back(i, j, ch);
                }

            }

        }

    }

    return moves;

};

word_consoleUI::word_consoleUI() : ConsoleUI<char>(3) {


};

array<shared_ptr<Player<char>>, 2> word_consoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:

            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        // case bgf::PlayerType::AI:

            // return std::make_shared<XOMinimaxPlayer>(name, symbol);

        case bgf::PlayerType::HUMAN:

        default:

            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);

        }

    };

    return {

        create_player("Player 1", '1'),

        create_player("Player 2", '2')
    };

};

optional<Move<char>> word_consoleUI::get_human_move(const Player<char>& player) {

    int x, y;

    cout << "\n" << player.get_name() << ", enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {

        std::cin.clear();

        cin.ignore();

        cout << "Invalid input. Please enter two numbers between 0 and 2: ";

    }

    char choice;

    cout << "Enter a capital letter: ";

    cin >> choice;

    cin.ignore();

    return Move<char>(x, y, choice);

};