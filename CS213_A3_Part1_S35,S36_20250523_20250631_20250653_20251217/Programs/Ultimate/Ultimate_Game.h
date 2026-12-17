#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class UltimateBoard : public bgf::Board<char> {
public:
    /// Marker used for empty cells and unclaimed sub-boards.
    static constexpr char BLANK = ' ';

    /// Marker stored in main_board when a sub-board fills with no winner.
    static constexpr char DRAW_MARK = 'D';

private:
    struct MoveRecord {
        int x;                  ///< Global row of the move [0..8].
        int y;                  ///< Global column of the move [0..8].
        char prev_sub_status;   ///< Status of main_board[x/3][y/3] before the move.
        std::optional<std::pair<int, int>> prev_forced_sub_board; ///< Active constraint before the move.
    };

    /// 3x3 meta-board tracking each sub-board's outcome (BLANK, 'X', 'O', or DRAW_MARK).
    std::array<std::array<char, 3>, 3> main_board{};

    /// Sub-board (br, bc) the next player must play in, or std::nullopt for free choice.
    std::optional<std::pair<int, int>> forced_sub_board;

    /// Stack of applied moves used to restore board/meta-board/constraint state on undo.
    std::vector<MoveRecord> move_history;

    /// Returns true if `sym` forms 3-in-a-row (row, column, or diagonal) in a 3x3 grid.
    static bool has_three_in_row(const std::array<std::array<char, 3>, 3>& grid, char sym);

    /// Checks whether `sym` has won sub-board (br, bc).
    bool check_sub_board_win(int br, int bc, char sym) const;

    /// Returns true if all 9 cells in sub-board (br, bc) are occupied.
    bool is_sub_board_full(int br, int bc) const;

    /// Returns true if every sub-board on the 3x3 meta-board is won or drawn.
    bool all_sub_boards_closed() const;

public:
    /// Initializes an empty 9x9 board, empty 3x3 meta-board, and free first move.
    UltimateBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool undo_move(const bgf::Move<char>& move) override;

    /// Returns true if `player` has 3 claimed sub-boards in a row on main_board.
    bool is_win(const bgf::Player<char>& player) const override;

    /// Returns true if neither player won on main_board and all 9 sub-boards are closed.
    bool is_draw(const bgf::Player<char>& player) const override;

    /// Deep-copies this board (including meta-board, constraint, and move history).
    std::unique_ptr<bgf::Board<char>> clone() const override;

    /// Returns all legal moves for `symbol` honoring forced and closed sub-boards.
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    /// Returns true if sub-board (br, bc) is already won or drawn (or out of range).
    bool is_sub_board_closed(int br, int bc) const;

    /// Returns the meta-board status (BLANK, 'X', 'O', or DRAW_MARK) of sub-board (br, bc).
    char get_sub_board_status(int br, int bc) const;

    /// Provides read-only access to the 3x3 meta-board.
    const std::array<std::array<char, 3>, 3>& get_main_board() const;

    /// Returns the currently forced sub-board (br, bc), or std::nullopt for free choice.
    std::optional<std::pair<int, int>> get_forced_sub_board() const;
};

/**
 * @brief Smart AI for Ultimate Tic-Tac-Toe.
 * Uses depth-limited alpha-beta minimax (backtracking) over cloned states.
 * Heuristic combines meta-board control and local sub-board line potential.
 */
class UltimateSmartPlayer : public bgf::Player<char> {
public:
    UltimateSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
private:
    char opponent_symbol() const;
    int evaluate(const UltimateBoard& b) const;
    int minimax(UltimateBoard& b, int depth, int alpha, int beta, bool maximizing) const;
    static constexpr int MAX_DEPTH = 5;
};

class UltimateConsoleUI : public bgf::ConsoleUI<char> {
private:
    /// Non-owning pointer to display meta-board status and forced sub-board on the 9x9 grid.
    const UltimateBoard* ultimate_board = nullptr;

    /// Prompts the user to select Human (1) or Random Computer (2) for Task 2.
    bgf::PlayerType prompt_ultimate_player_type(const std::string& label);

    /// Prints a horizontal border line for a major row of sub-boards with status tags.
    void print_major_border(int br, bool is_inner_divider) const;

public:
    explicit UltimateConsoleUI(const UltimateBoard* board_ptr = nullptr);

    /// Attaches the UltimateBoard used to annotate sub-board status on display.
    void set_board_ptr(const UltimateBoard* board_ptr);

    /// Renders the 9x9 grid (with sub-board badges [X]/[O]/[D]/[*]) and 3x3 meta-board.
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;

    /// Prompts names and types for Player X and Player O.
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    /// Displays the current sub-board constraint and reads global (x, y) coordinates [0..8].
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
