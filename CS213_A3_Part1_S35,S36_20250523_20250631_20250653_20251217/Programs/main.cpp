/**
 * @file main.cpp
 * @brief Part 1 console menu for the board games suite.
 *
 * Includes the Task 2 group games selected for Part 1:
 *  - Ultimate Tic-Tac-Toe
 *  - Obstacles Tic-Tac-Toe
 * plus the XO reference game from the framework.
 */

#include "BoardGame_Framework.h"
#include "Obstacle_Game.h"
#include "Ultimate_Game.h"

#include <iostream>
#include <limits>

namespace {

void clear_bad_input() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void play_ultimate() {
    auto board = std::make_shared<UltimateBoard>();
    auto ui = std::make_shared<UltimateConsoleUI>(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_obstacles() {
    auto ui = std::make_shared<ObstacleConsoleUI>();
    auto board = std::make_shared<ObstacleBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

} // namespace

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "   (Part 1 - Group Games)\n"
                  << "==============================\n"
                  << "1. Ultimate Tic-Tac-Toe\n"
                  << "2. Obstacles Tic-Tac-Toe (6x6)\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            clear_bad_input();
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
        case 1:
            play_ultimate();
            break;
        case 2:
            play_obstacles();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
