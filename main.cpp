#include "BoardGame_Framework.h"
#include "Numerical.h"


#include <iostream>

void play_Num() {
    auto ui = std::make_shared<NumerConsolUI>();
    auto board = std::make_shared<NumerBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n1. Numerical_tic tac toe (3x3)\n" << "0. Exit\n" << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_Num();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
