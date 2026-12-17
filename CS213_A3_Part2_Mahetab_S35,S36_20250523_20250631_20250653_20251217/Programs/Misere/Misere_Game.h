#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board implementation for Game #5: Misere Tic-Tac-Toe (3x3).
 *
 * Inverse Tic-Tac-Toe: players try to force their opponent into completing
 * three-in-a-row. Any player who completes 3 of their own marks in a row,
 * column, or diagonal loses immediately (via is_lose()). If all 9 cells fill
 * without either player making 3-in-a-row, the game ends in a draw.
 */
class MisereBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';

private:
    bool has_three_in_row(char sym) const;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Exact Alpha-Beta Minimax Smart AI player for Misere Tic-Tac-Toe.
 *
 * Evaluates all reachable 3x3 Misere states on cloned board copies, avoiding
 * 3-in-a-row for itself while steering the opponent into forced 3-in-a-row.
 */
class MisereSmartPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int alphabeta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    MisereSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for Misere Tic-Tac-Toe (Human, Random Computer, Smart AI).
 */
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
