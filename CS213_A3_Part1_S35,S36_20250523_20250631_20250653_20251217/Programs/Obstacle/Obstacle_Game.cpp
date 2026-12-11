/**
 * @file Obstacle_Game.cpp
 * @brief Implementation of Obstacle Tic-Tac-Toe (6x6, 4-in-a-row, 2 obstacles per round).
 */

#include "Obstacle_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

ObstacleBoard::ObstacleBoard(unsigned int seed)
    : bgf::Board<char>(6, 6, BLANK), rng(seed) {}

void ObstacleBoard::add_random_obstacles(int count) {
    std::vector<std::pair<int, int>> empties;
    empties.reserve(static_cast<size_t>(rows * columns));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                empties.emplace_back(r, c);
            }
        }
    }

    std::shuffle(empties.begin(), empties.end(), rng);
    int to_place = std::min(count, static_cast<int>(empties.size()));
    for (int i = 0; i < to_place; ++i) {
        board[empties[i].first][empties[i].second] = OBSTACLE;
    }
}

bool ObstacleBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || (sym != 'X' && sym != 'O')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    ++round_moves;

    // After every round (one move by each player), add two random obstacles,
    // but only if the round-completing move did not already end the game.
    if (round_moves == 2) {
        round_moves = 0;
        if (!has_four_in_row(sym) && !has_four_in_row((sym == 'X') ? 'O' : 'X')) {
            add_random_obstacles(2);
        }
    }

    return true;
}

bool ObstacleBoard::has_four_in_row(char sym) const {
    static const int dr[4] = {0, 1, 1, 1};
    static const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != sym) continue;
            for (int d = 0; d < 4; ++d) {
                bool ok = true;
                for (int k = 1; k < WIN_LENGTH; ++k) {
                    int nr = r + dr[d] * k;
                    int nc = c + dc[d] * k;
                    if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
                        ok = false;
                        break;
                    }
                }
                if (ok) return true;
            }
        }
    }
    return false;
}

bool ObstacleBoard::is_win(const bgf::Player<char>& player) const {
    return has_four_in_row(player.get_symbol());
}

bool ObstacleBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    if (has_four_in_row('X') || has_four_in_row('O')) {
        return false;
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                return false;
            }
        }
    }
    return true;
}

std::vector<bgf::Move<char>> ObstacleBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (has_four_in_row('X') || has_four_in_row('O')) {
        return moves;
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> ObstacleBoard::clone() const {
    return std::make_unique<ObstacleBoard>(*this);
}

// ==================== ObstacleConsoleUI ====================

ObstacleConsoleUI::ObstacleConsoleUI() : bgf::ConsoleUI<char>(3) {}

bgf::PlayerType ObstacleConsoleUI::prompt_obstacle_player_type(const std::string& label) {
    std::cout << "Choose " << label << " type:\n"
              << "1. Human\n"
              << "2. Random Computer\n> ";
    int choice = 1;
    while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
        if (std::cin.eof()) {
            return bgf::PlayerType::HUMAN;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }
    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

void ObstacleConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Obstacles Tic-Tac-Toe  (# = obstacle, 4-in-a-row wins)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstacleConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_obstacle_player_type(label);
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> ObstacleConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) [0 to 5]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 5 || y < 0 || y > 5) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 5: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
