/**
 * @file Infinity_Game.cpp
 * @brief Implementation of InfinityBoard and InfinityConsoleUI.
 */

#include "Infinity_Game.h"

#include <iostream>
#include <limits>
#include <utility>

// ==================== InfinityBoard ====================

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::has_three_in_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) ||
            (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)) {
            return true;
        }
    }
    return (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) ||
           (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym);
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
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
    active_marks.push_back(Mark{ x, y, sym });
    ++n_moves;

    std::optional<Mark> removed = std::nullopt;
    if (static_cast<int>(active_marks.size()) > MAX_ACTIVE_MARKS) {
        Mark oldest = active_marks.front();
        active_marks.pop_front();
        board[oldest.x][oldest.y] = BLANK;
        removed = oldest;
    }

    move_history.push_back(MoveRecord{ x, y, sym, removed });
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    if (move_history.empty()) {
        return false;
    }

    const MoveRecord& last = move_history.back();
    if (last.x != move.get_x() || last.y != move.get_y() || last.symbol != move.get_symbol()) {
        return false;
    }

    if (active_marks.empty()) {
        return false;
    }

    active_marks.pop_back();
    board[last.x][last.y] = BLANK;
    --n_moves;

    if (last.removed_oldest.has_value()) {
        const Mark& restored = *last.removed_oldest;
        board[restored.x][restored.y] = restored.symbol;
        active_marks.push_front(restored);
    }

    move_history.pop_back();
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    // With at most 6 active marks on a 9-cell grid, the board never fills.
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if ((symbol != 'X' && symbol != 'O') || has_three_in_row('X') || has_three_in_row('O')) {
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

std::optional<InfinityBoard::Mark> InfinityBoard::get_next_to_vanish() const {
    if (static_cast<int>(active_marks.size()) < MAX_ACTIVE_MARKS) {
        return std::nullopt;
    }
    return active_marks.front();
}

// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI(const InfinityBoard* board_ptr)
    : bgf::ConsoleUI<char>(3), infinity_board(board_ptr) {
}

void InfinityConsoleUI::set_board_ptr(const InfinityBoard* board_ptr) {
    infinity_board = board_ptr;
}

bgf::PlayerType InfinityConsoleUI::prompt_infinity_player_type(const std::string& label) {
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

void InfinityConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Infinity Tic-Tac-Toe (After 6 moves, oldest mark vanishes each turn)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (infinity_board != nullptr) {
        auto next_vanish = infinity_board->get_next_to_vanish();
        if (next_vanish.has_value()) {
            std::cout << "  Next mark to vanish: '" << next_vanish->symbol
                      << "' at (" << next_vanish->x << ", " << next_vanish->y << ")\n\n";
        }
        else {
            std::cout << "  Active marks: " << infinity_board->get_active_mark_count()
                      << " / " << InfinityBoard::MAX_ACTIVE_MARKS << "\n\n";
        }
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_infinity_player_type(label);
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

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) [0 to 2]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
