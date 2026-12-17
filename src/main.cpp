#include <iostream>
#include <limits>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS.h"
#include "InfinityXO.h"
#include "Numerical.h"
#include "Four in a row.h"
#include "khamsa.h"
#include "word_tictactoe.h"
#include "MisereXO.h"
#include "Pyramid.h"
#include "MemoryXO.h"
#include "DiamondXO.h"
#include "fourXfour.h"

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

void play_khamsa() {
   auto ui = std::make_shared<khamsa_consoleUI>();
   auto board = std::make_shared<khamsa_board>();
   auto players = ui->setup_players();
   bgf::GameEngine<char> game(board, players, ui);
   game.run();
}

 void play_word_tictactoe() {
   auto ui = std::make_shared<word_consoleUI>();
   auto board = std::make_shared<word_board>();
   auto players = ui->setup_players();
   bgf::GameEngine<char> game(board, players, ui);
   game.run();
 }

 void play_misere() {
   auto ui = std::make_shared<MisereConsoleUI>();
   auto board = std::make_shared<MisereBoard>();
   auto players = ui->setup_players();
   bgf::GameEngine<char> game(board, players, ui);
   game.run();
 }

 void play_pyramid() {
   auto ui = std::make_shared<PyramidConsoleUI>();
   auto board = std::make_shared<PyramidBoard>();
   auto players = ui->setup_players();
   bgf::GameEngine<char> game(board, players, ui);
   game.run();
 }

void play_MemoryXO() {
  auto ui = std::make_shared<Memory_XOConsoleUI>();
  auto board = std::make_shared<Memory_XOBoard>();
  auto players = ui->setup_players();
  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_diamond_xo() {
  auto ui = std::make_shared<DiamondXOConsoleUI>();
  auto board = std::make_shared<DiamondXOBoard>();
  auto players = ui->setup_players();
  bgf::GameEngine<char> game(board, players, ui);
  game.run();
}

void play_four_x_four() {
  auto ui = std::make_shared<fourXfourConsoleUI>();
  auto board = std::make_shared<fourXfourBoard>();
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
              << "6. Khamsa (5x5)\n"
              << "7. Word Tic-Tac-Toe (3x3)\n"
              << "8. Misere X-O (3x3)\n"
              << "9. Pyramid X-O\n"
              <<"10. Memory X-O\n"
              << "11. Diamond X-O\n"
              << "12. Four X Four\n"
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
      case 6:
        play_khamsa();
        break;
      case 7:
        play_word_tictactoe();
        break;
      case 8:
        play_misere();
        break;
      case 9:
        play_pyramid();
        break;
      case 10:
        play_MemoryXO();
        break;
      case 11:
        play_diamond_xo();
        break;
      case 12:
        play_four_x_four();
        break;
      default:
        std::cout << "Invalid choice. Try again.\n";
        break;
    }
  }
  return 0;
}
