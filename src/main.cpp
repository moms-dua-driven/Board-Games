#include <iostream>
#include <limits>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS.h"
#include "InfinityXO.h"
#include "Numerical.h"
#include "Four in a row.h"
void play_connect4() {
  auto ui = std::make_shared<Connect4_ConsoleUI>();
  auto board = std::make_shared<Connect4_Board>();
  auto players = ui->setup_players();
  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_xo() {
  auto ui = std::make_shared<XOConsoleUI>();
  auto board = std::make_shared<XOBoard>();
  auto players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_infinity_xo()
{
    auto ui = std::make_shared<InfintyXOConsoleUI>();
    auto board = std::make_shared<InfintyXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_numerical(){
  auto ui = make_shared<NumerConsolUI>();
  auto board = make_shared<NumerBoard>();
  auto players = ui->setup_players();

  bgf::GameEngine<int> game(board, players, ui);
  game.run();
}

void play_SUS()
{
  auto ui = std::make_shared<SUSConsoleUI>();
  auto board = std::make_shared<SUSBoard>();
  auto players = ui->setup_players();

  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

int main() {
  while (true) {
    std::cout << "\n==============================\n"
              << "   FCAI Board Games Menu\n"
              << "==============================\n"
              << "1. Classic X-O (3x3)\n"
              << "2. Infinity X-O (3x3)\n"
              << "3. Numerical X-O (3x3)\n"
              << "4. SUS (3x3)\n"
              << "5. Connect4 (6x7)\n"
              << "0. Exit\n"
              << "Choose a game: ";
    int choice;
    if (!(std::cin >> choice)) {
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      continue;
    }

    if (choice == 0) break;

    switch (choice) {
      case 1:
        play_xo();
        break;
      case 2:
        play_infinity_xo();
          break;
      case 3:
        play_numerical();
        break;
      case 4:
        play_SUS();
        break;
      case 5:
        play_connect4();
        break;
      default:
        std::cout << "Invalid choice. Try again.\n";
        break;
    }
  }
  return 0;
}
