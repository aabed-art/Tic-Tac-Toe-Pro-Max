#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board implementation for Game #6: Diamond Tic-Tac-Toe.
 *
 * Uses a 5x5 diamond-shaped grid (25 playable cells arranged in rows of widths
 * 1, 3, 5, 7, 5, 3, 1 inside a 7x7 matrix where |r - 3| + |c - 3| <= 3).
 * A player wins by simultaneously completing a line of 3 marks and a line of 4
 * marks in different directions (horizontal, vertical, or either diagonal);
 * the two lines may share one common mark.
 */
class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr int GRID_SIZE = 7;
    static constexpr int CENTER = 3;
    static constexpr int TOTAL_CELLS = 25;
    static constexpr char BLANK = ' ';
    static constexpr char OUTSIDE = '#';

    /// Returns true if (x, y) lies inside the 25-cell diamond.
    static bool is_diamond_cell(int x, int y);

    /// Returns true if `sym` has both a 3-in-a-row and a 4-in-a-row in different directions.
    bool has_diamond_win(char sym) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Alpha-Beta Minimax Smart AI player for Diamond Tic-Tac-Toe.
 *
 * Uses depth-limited Minimax with Alpha-Beta pruning, center/neighbor move
 * ordering, and a multi-direction line-synergy heuristic on cloned boards.
 */
class DiamondSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;
    static constexpr int WIN_SCORE = 100000;

    char opponent_symbol() const;
    int score_player_position(const DiamondBoard& sim_board, char sym, char opp) const;
    int evaluate_board(const DiamondBoard& sim_board) const;
    std::vector<bgf::Move<char>> order_moves(
        const DiamondBoard& sim_board,
        const std::vector<bgf::Move<char>>& moves) const;
    int alphabeta(
        DiamondBoard& sim_board,
        int depth,
        int alpha,
        int beta,
        bool is_maximizing) const;

public:
    DiamondSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for Diamond Tic-Tac-Toe (renders the diamond grid and reads coordinates).
 */
class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
