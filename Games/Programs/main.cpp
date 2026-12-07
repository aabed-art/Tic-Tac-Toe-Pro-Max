/**
 * @file main.cpp
 * @brief Unified console menu entry point for the FCAI Board Games Suite (Part 1).
 *
 * All program files are organized in this single directory so the application
 * builds cleanly with standard C++17 and no third-party dependencies.
 */

#include "BoardGame_Framework.h"
#include "Ultimate_Game.h"

// TODO (Part 1 - Group Game 2): Include the second group game header here
// (from #9 Numerical, #10 Obstacles, #11 Infinity, or #13 Memory Tic-Tac-Toe).
// Example:
// #include "Numerical_Game.h"

// TODO (Part 2): Include Group Game 3 and Individual Games #1 - #8 here.

#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

// ==================== Part 1 Game Launchers ====================

/**
 * @brief Sets up and runs Ultimate Tic-Tac-Toe (Group Game #12) via GameEngine.
 */
void play_ultimate_tic_tac_toe() {
    auto board = std::make_shared<UltimateBoard>();
    auto ui = std::make_shared<UltimateConsoleUI>(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

/**
 * @brief Placeholder launcher for the second Part 1 group game.
 */
void play_group_game_2_placeholder() {
    std::cout << "\n[Placeholder] Group Game 2 has not been implemented yet.\n"
              << "Add your second Part 1 group game (#9 Numerical, #10 Obstacles,\n"
              << "#11 Infinity, or #13 Memory Tic-Tac-Toe) in this directory,\n"
              << "include its header in main.cpp, and launch it with bgf::GameEngine.\n";
}

// ==================== Main Menu ====================

int main() {
    while (true) {
        std::cout << "\n========================================\n"
                  << "      FCAI Board Games Suite (Part 1)\n"
                  << "========================================\n"
                  << "1. Ultimate Tic-Tac-Toe (Group Game #12)\n"
                  << "2. Group Game 2 (Part 1 Placeholder)\n"
                  // TODO (Part 2): Add Group Game 3 and Individual Games #1 - #8 here
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                break;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
        case 1:
            play_ultimate_tic_tac_toe();
            break;
        case 2:
            play_group_game_2_placeholder();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
