/**
 * @file main.cpp
 * @brief Console menu for the FCAI board games suite.
 *
 * Includes group and individual Tic-Tac-Toe variants:
 *  - Ultimate Tic-Tac-Toe
 *  - Obstacles Tic-Tac-Toe
 *  - Infinity Tic-Tac-Toe (Game #11)
 *  - SUS (Game #1)
 *  - Four-in-a-Row (Game #2)
 *  - Misere Tic-Tac-Toe (Game #5)
 *  - Diamond Tic-Tac-Toe (Game #6)
 */

#include "BoardGame_Framework.h"
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "FourByFour_Game.h"
#include "FiveByFive_Game.h"
#include "Infinity_Game.h"
#include "Misere_Game.h"
#include "Obstacle_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "Ultimate_Game.h"
#include "Word_Game.h"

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

    void play_infinity()
    {
        auto board = std::make_shared<InfinityBoard>();
        auto ui = std::make_shared<InfinityConsoleUI>(board.get());
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_misere()
    {
        auto board = std::make_shared<MisereBoard>();
        auto ui = std::make_shared<MisereConsoleUI>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_diamond()
    {
        auto board = std::make_shared<DiamondBoard>();
        auto ui = std::make_shared<DiamondConsoleUI>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_four_by_four()
    {
        auto board = std::make_shared<FourByFourBoard>();
        auto ui = std::make_shared<FourByFourConsoleUI>();
        auto players = ui->setup_players();
        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_five_by_five()
    {
        auto board = std::make_shared<FiveByFiveBoard>();
        auto ui = std::make_shared<FiveByFiveConsoleUI>();
        auto players = ui->setup_players();
        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_pyramid()
    {
        auto board = std::make_shared<PyramidBoard>();
        auto ui = std::make_shared<PyramidConsoleUI>();
        auto players = ui->setup_players();
        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }

    void play_word()
    {
        auto board = std::make_shared<WordBoard>();
        auto ui = std::make_shared<WordConsoleUI>();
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
                  << "   (Group Games)\n"
                  << "==============================\n\n"
                  << "1. Ultimate Tic-Tac-Toe\n"
                  << "2. Obstacles Tic-Tac-Toe (6x6)\n"
                  << "3. Infinity Tic-Tac-Toe (3x3)\n\n"
                  << "==============================\n"
                  << "   (Individual Games)\n"
                  << "==============================\n\n"
                  << "4. SUS (3x3)\n"
                  << "5. Four-in-a-Row (6x7)\n"
                  << "6. Misere Tic-Tac-Toe (3x3)\n"
                  << "7. Diamond Tic-Tac-Toe (5x5 Diamond)\n"
                  << "8. 4x4 Tic-Tac-Toe (Moving Tokens)\n"
                  << "9. 5x5 Tic-Tac-Toe (Most 3-in-a-rows)\n"
                  << "10. Pyramid Tic-Tac-Toe\n"
                  << "11. Word Tic-Tac-Toe\n"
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
            play_infinity();
            break;
        case 4:
            play_sus();
            break;
        case 5:
            play_four_in_a_row();
            break;
        case 6:
            play_misere();
            break;
        case 7:
            play_diamond();
            break;
        case 8:
            play_four_by_four();
            break;
        case 9:
            play_five_by_five();
            break;
        case 10:
            play_pyramid();
            break;
        case 11:
            play_word();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
