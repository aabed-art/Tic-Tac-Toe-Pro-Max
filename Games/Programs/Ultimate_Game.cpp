/**
 * @file Ultimate_Game.cpp
 * @brief Implementation of UltimateBoard and UltimateConsoleUI.
 */

#include "Ultimate_Game.h"

#include <iostream>
#include <limits>

// ==================== UltimateBoard ====================

UltimateBoard::UltimateBoard()
    : bgf::Board<char>(9, 9, BLANK) {
    for (auto& row : main_board) {
        row.fill(BLANK);
    }
}

bool UltimateBoard::has_three_in_row(const std::array<std::array<char, 3>, 3>& grid, char sym) {
    // Check all 3 rows and 3 columns.
    for (int i = 0; i < 3; ++i) {
        if ((grid[i][0] == sym && grid[i][1] == sym && grid[i][2] == sym) ||
            (grid[0][i] == sym && grid[1][i] == sym && grid[2][i] == sym)) {
            return true;
        }
    }
    // Check both main and anti-diagonals.
    return (grid[0][0] == sym && grid[1][1] == sym && grid[2][2] == sym) ||
           (grid[0][2] == sym && grid[1][1] == sym && grid[2][0] == sym);
}

bool UltimateBoard::check_sub_board_win(int br, int bc, char sym) const {
    std::array<std::array<char, 3>, 3> sub{};
    int base_r = br * 3;
    int base_c = bc * 3;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            sub[r][c] = board[base_r + r][base_c + c];
        }
    }
    return has_three_in_row(sub, sym);
}

bool UltimateBoard::is_sub_board_full(int br, int bc) const {
    int base_r = br * 3;
    int base_c = bc * 3;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[base_r + r][base_c + c] == BLANK) {
                return false;
            }
        }
    }
    return true;
}

bool UltimateBoard::is_sub_board_closed(int br, int bc) const {
    if (br < 0 || br >= 3 || bc < 0 || bc >= 3) {
        return true;
    }
    return main_board[br][bc] != BLANK;
}

bool UltimateBoard::all_sub_boards_closed() const {
    for (int br = 0; br < 3; ++br) {
        for (int bc = 0; bc < 3; ++bc) {
            if (!is_sub_board_closed(br, bc)) {
                return false;
            }
        }
    }
    return true;
}

char UltimateBoard::get_sub_board_status(int br, int bc) const {
    if (br < 0 || br >= 3 || bc < 0 || bc >= 3) {
        return BLANK;
    }
    return main_board[br][bc];
}

const std::array<std::array<char, 3>, 3>& UltimateBoard::get_main_board() const {
    return main_board;
}

std::optional<std::pair<int, int>> UltimateBoard::get_forced_sub_board() const {
    return forced_sub_board;
}

bool UltimateBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Note: Like XOBoard, update_board validates symbol membership ('X'/'O') while
    // relying on GameEngine to enforce alternating player turns.
    if (!in_bounds(x, y) || (sym != 'X' && sym != 'O')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }

    // Convert global 9x9 coordinates into meta-board (br, bc) and local (sr, sc).
    int br = x / 3;
    int bc = y / 3;
    int sr = x % 3;
    int sc = y % 3;

    // Disallow moves inside sub-boards that are already won or drawn.
    if (is_sub_board_closed(br, bc)) {
        return false;
    }

    // Enforce the active forced sub-board constraint when one is set.
    if (forced_sub_board.has_value() &&
        (forced_sub_board->first != br || forced_sub_board->second != bc)) {
        return false;
    }

    // Record pre-move state before mutating so undo_move() can restore everything cleanly.
    move_history.push_back(MoveRecord{ x, y, main_board[br][bc], forced_sub_board });

    board[x][y] = sym;
    ++n_moves;

    // Evaluate sub-board win before draw so winning on the 9th cell claims the board.
    if (check_sub_board_win(br, bc, sym)) {
        main_board[br][bc] = sym;
    }
    else if (is_sub_board_full(br, bc)) {
        main_board[br][bc] = DRAW_MARK;
    }

    // Route the next player to sub-board (sr, sc), or grant free choice if it is closed.
    if (is_sub_board_closed(sr, sc)) {
        forced_sub_board = std::nullopt;
    }
    else {
        forced_sub_board = std::make_pair(sr, sc);
    }

    return true;
}

bool UltimateBoard::undo_move(const bgf::Move<char>& move) {
    if (move_history.empty()) {
        return false;
    }

    const MoveRecord& last = move_history.back();
    if (last.x != move.get_x() || last.y != move.get_y()) {
        return false;
    }

    int br = last.x / 3;
    int bc = last.y / 3;

    board[last.x][last.y] = BLANK;
    --n_moves;
    main_board[br][bc] = last.prev_sub_status;
    forced_sub_board = last.prev_forced_sub_board;
    move_history.pop_back();
    return true;
}

bool UltimateBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (sym != 'X' && sym != 'O') {
        return false;
    }
    return has_three_in_row(main_board, sym);
}

bool UltimateBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    // A draw occurs when all 9 sub-boards are closed without a 3-in-a-row on main_board.
    // Checking closed sub-boards (instead of n_moves == 81) handles games where won
    // sub-boards still have empty cells remaining.
    return !has_three_in_row(main_board, 'X') &&
           !has_three_in_row(main_board, 'O') &&
           all_sub_boards_closed();
}

std::unique_ptr<bgf::Board<char>> UltimateBoard::clone() const {
    return std::make_unique<UltimateBoard>(*this);
}

std::vector<bgf::Move<char>> UltimateBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (has_three_in_row(main_board, 'X') || has_three_in_row(main_board, 'O')) {
        return moves;
    }

    auto collect_sub_board = [&](int br, int bc) {
        if (is_sub_board_closed(br, bc)) {
            return;
        }
        int base_r = br * 3;
        int base_c = bc * 3;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int gx = base_r + r;
                int gy = base_c + c;
                if (board[gx][gy] == BLANK) {
                    moves.emplace_back(gx, gy, symbol);
                }
            }
        }
    };

    if (forced_sub_board.has_value()) {
        collect_sub_board(forced_sub_board->first, forced_sub_board->second);
    }
    else {
        for (int br = 0; br < 3; ++br) {
            for (int bc = 0; bc < 3; ++bc) {
                collect_sub_board(br, bc);
            }
        }
    }

    return moves;
}

// ==================== UltimateConsoleUI ====================

UltimateConsoleUI::UltimateConsoleUI(const UltimateBoard* board_ptr)
    : bgf::ConsoleUI<char>(1), ultimate_board(board_ptr) {
}

void UltimateConsoleUI::set_board_ptr(const UltimateBoard* board_ptr) {
    ultimate_board = board_ptr;
}

bgf::PlayerType UltimateConsoleUI::prompt_ultimate_player_type(const std::string& label) {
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

void UltimateConsoleUI::print_major_border(int br, bool is_inner_divider) const {
    char fill = is_inner_divider ? '=' : '-';
    std::cout << "      ";

    for (int bc = 0; bc < 3; ++bc) {
        if (bc > 0) {
            std::cout << ' ';
        }

        // Annotate each 13-character sub-board top border with [X], [O], [D], [*], or [ ]
        // when ultimate_board is attached and br is a valid major row (0..2).
        if (ultimate_board != nullptr && br >= 0 && br < 3) {
            char status = ultimate_board->get_sub_board_status(br, bc);
            auto forced = ultimate_board->get_forced_sub_board();
            char badge = ' ';
            if (status != UltimateBoard::BLANK) {
                badge = status;
            }
            else if (forced.has_value() && forced->first == br && forced->second == bc) {
                badge = '*';
            }
            std::cout << '+' << fill << fill << '[' << badge << ']'
                      << std::string(6, fill) << '+';
        }
        else {
            std::cout << '+' << std::string(11, fill) << '+';
        }
    }
    std::cout << '\n';
}

void UltimateConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != 9 || matrix[0].size() != 9) {
        bgf::ConsoleUI<char>::display_board_matrix(matrix);
        return;
    }

    std::cout << "\n        0   1   2     3   4   5     6   7   8\n";
    print_major_border(0, false);

    for (int r = 0; r < 9; ++r) {
        if (r > 0 && r % 3 == 0) {
            print_major_border(r / 3, true);
        }
        else if (r > 0) {
            std::cout << "      |---+---+---| |---+---+---| |---+---+---|\n";
        }

        std::cout << "  " << r << "   |";
        for (int c = 0; c < 9; ++c) {
            char ch = matrix[r][c];
            std::cout << ' ' << (ch == UltimateBoard::BLANK ? '.' : ch) << ' ';
            if (c % 3 == 2) {
                std::cout << '|';
                if (c < 8) {
                    std::cout << " |";
                }
            }
            else {
                std::cout << '|';
            }
        }
        std::cout << '\n';
    }
    print_major_border(-1, false);

    if (ultimate_board != nullptr) {
        const auto& meta = ultimate_board->get_main_board();
        std::cout << "\n  Main Meta-Board (3x3)   [* = active, D = draw]:\n";
        std::cout << "     0   1   2\n";
        std::cout << "   +---+---+---+\n";
        for (int br = 0; br < 3; ++br) {
            std::cout << " " << br << " |";
            for (int bc = 0; bc < 3; ++bc) {
                char status = meta[br][bc];
                char display_ch = (status == UltimateBoard::BLANK) ? '.' : status;
                std::cout << ' ' << display_ch << " |";
            }
            std::cout << "\n   +---+---+---+\n";
        }

        auto forced = ultimate_board->get_forced_sub_board();
        if (forced.has_value()) {
            int br = forced->first;
            int bc = forced->second;
            std::cout << "  Active Sub-Board: (" << br << ", " << bc << ") "
                      << "[x: " << (br * 3) << ".." << (br * 3 + 2)
                      << ", y: " << (bc * 3) << ".." << (bc * 3 + 2) << "]\n";
        }
        else {
            std::cout << "  Active Sub-Board: ANY open sub-board\n";
        }
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> UltimateConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_ultimate_player_type(label);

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

std::optional<bgf::Move<char>> UltimateConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board_ptr = dynamic_cast<const UltimateBoard*>(player.get_board_ptr());
    if (board_ptr != nullptr) {
        auto forced = board_ptr->get_forced_sub_board();
        if (forced.has_value()) {
            int br = forced->first;
            int bc = forced->second;
            std::cout << "\nConstraint: You must play in sub-board (" << br << ", " << bc
                      << ") -> valid x in [" << (br * 3) << ".." << (br * 3 + 2)
                      << "], y in [" << (bc * 3) << ".." << (bc * 3 + 2) << "].";
        }
        else {
            std::cout << "\nFree choice: You may play in any open sub-board.";
        }
    }

    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) [0 to 8]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 8 || y < 0 || y > 8) {
        // Note: GameEngine::run() keeps requesting moves if std::nullopt is returned,
        // so closed stdin (EOF) is only expected in non-interactive edge cases.
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 8: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
