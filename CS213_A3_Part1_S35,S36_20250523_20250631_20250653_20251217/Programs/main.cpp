/**
 * @file main.cpp
 * @brief Part 1 console menu for the board games suite.
 *
 * Includes the Task 2 group games selected for Part 1 and Task 3 individual games:
 *  - Ultimate Tic-Tac-Toe
 *  - Obstacles Tic-Tac-Toe
 *  - SUS (Game #1)
 *  - Four-in-a-Row (Game #2)
 */

#include "BoardGame_Framework.h"
#include "FourInARow_Game.h"
#include "Obstacle_Game.h"
#include "SUS_Game.h"
#include "Ultimate_Game.h"

#include <iostream>
#include <limits>

namespace
{

    void clear_bad_input()
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    void play_ultimate()
    {
        auto board = std::make_shared<UltimateBoard>();
        auto ui = std::make_shared<UltimateConsoleUI>(board.get());
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_obstacles()
    {
        auto ui = std::make_shared<ObstacleConsoleUI>();
        auto board = std::make_shared<ObstacleBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_sus()
    {
        auto board = std::make_shared<SUSBoard>();
        auto ui = std::make_shared<SUSConsoleUI>(board.get());
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_four_in_a_row()
    {
        auto board = std::make_shared<FourInARowBoard>();
        auto ui = std::make_shared<FourInARowConsoleUI>(board.get());
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

} // namespace

int main()
{
    while (true)
    {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n\n"
                  << "==============================\n"
                  << "   (Part 1 - Group Games)\n"
                  << "==============================\n\n"
                  << "1. Ultimate Tic-Tac-Toe\n"
                  << "2. Obstacles Tic-Tac-Toe (6x6)\n\n"
                  << "==============================\n"
                  << "   (Part 2 - Individual Games)\n"
                  << "==============================\n\n"
                  << "3. SUS (3x3)\n"
                  << "4. Four-in-a-Row (6x7)\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice = -1;
        if (!(std::cin >> choice))
        {
            if (std::cin.eof())
            {
                break;
            }
            clear_bad_input();
            continue;
        }

        if (choice == 0)
        {
            break;
        }

        switch (choice)
        {
        case 1:
            play_ultimate();
            break;
        case 2:
            play_obstacles();
            break;
        case 3:
            play_sus();
            break;
        case 4:
            play_four_in_a_row();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
