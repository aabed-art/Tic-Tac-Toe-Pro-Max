#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board implementation for Group Game #11: Infinity Tic-Tac-Toe (3x3).
 *
 * Played on a standard 3x3 grid. Once 6 marks are on the board, placing a new
 * mark (starting on the 7th move) causes the oldest mark on the board to
 * vanish so each player holds at most 3 active marks at any time. The first
 * player to align 3 of their active marks in a row, column, or diagonal wins.
 */
class InfinityBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_ACTIVE_MARKS = 6;

    struct Mark {
        int x;
        int y;
        char symbol;
    };

private:
    struct MoveRecord {
        int x;
        int y;
        char symbol;
        std::optional<Mark> removed_oldest;
    };

    std::deque<Mark> active_marks;
    std::vector<MoveRecord> move_history;

    bool has_three_in_row(char sym) const;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    /// Returns the oldest mark that will vanish on the next move if 6 marks are active.
    std::optional<Mark> get_next_to_vanish() const;
    int get_active_mark_count() const { return static_cast<int>(active_marks.size()); }
};

/**
 * @brief Depth-limited Minimax Smart AI for Infinity Tic-Tac-Toe.
 * Uses backtracking (minimax + alpha-beta) over cloned states. Depth-limited
 * because the vanish rule can create long/cyclic play.
 */
class InfinitySmartPlayer : public bgf::Player<char> {
public:
    InfinitySmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
private:
    char opponent_symbol() const;
    int evaluate(const InfinityBoard& b) const;
    int minimax(InfinityBoard& b, int depth, int alpha, int beta, bool maximizing) const;
    static constexpr int MAX_DEPTH = 8;
};

/**
 * @brief Console UI for Infinity Tic-Tac-Toe (Human / Random / Smart AI).
 */
class InfinityConsoleUI : public bgf::ConsoleUI<char> {
private:
    const InfinityBoard* infinity_board = nullptr;

public:
    explicit InfinityConsoleUI(const InfinityBoard* board_ptr = nullptr);

    void set_board_ptr(const InfinityBoard* board_ptr);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
