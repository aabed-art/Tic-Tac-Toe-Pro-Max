#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board implementation for Game #2: Four-in-a-Row (6x7).
 *
 * A 2D Connect-Four variant on a 6-row by 7-column grid. Each move places
 * the player's mark ('X' or 'O') into the lowest available square (largest row
 * index) of the chosen column. The first player to align 4 of their marks
 * horizontally, vertically, or diagonally wins.
 */
class FourInARowBoard : public bgf::Board<char> {
public:
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;
    static constexpr int WIN_LENGTH = 4;
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    /// Returns the lowest empty row index [0..5] in `col`, or -1 if full/invalid.
    int get_lowest_empty_row(int col) const;

    /// Returns true if `sym` has 4 consecutive marks in any direction.
    bool has_four_in_row(char sym) const;
};

/**
 * @brief Alpha-Beta Minimax Smart AI player for Four-in-a-Row.
 *
 * Uses depth-limited Minimax with Alpha-Beta pruning, center-first column
 * move ordering, and a 69-window + center-control heuristic on cloned boards.
 */
class FourInARowSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;
    static constexpr int WIN_SCORE = 100000;

    char opponent_symbol() const;
    int evaluate_window(char c0, char c1, char c2, char c3, char ai_sym, char opp_sym) const;
    int evaluate_board(const FourInARowBoard& sim_board) const;
    int alphabeta(FourInARowBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourInARowSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for Four-in-a-Row (prompts for column 0..6).
 */
class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
private:
    const FourInARowBoard* connect_board = nullptr;

public:
    explicit FourInARowConsoleUI(const FourInARowBoard* board_ptr = nullptr);

    void set_board_ptr(const FourInARowBoard* board_ptr);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
