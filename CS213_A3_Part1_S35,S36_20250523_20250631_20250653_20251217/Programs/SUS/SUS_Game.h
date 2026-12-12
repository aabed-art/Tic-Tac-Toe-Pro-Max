#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board implementation for Game #1: SUS (3x3).
 *
 * Players take turns placing either 'S' or 'U' (each player keeps the same
 * letter every turn) on an empty cell of the 3x3 grid. A player scores 1 point
 * for every "S-U-S" sequence (horizontal, vertical, or diagonal) completed by
 * their move. The game ends when all 9 cells are filled, and the player with
 * more "S-U-S" points wins (equal points result in a draw).
 */
class SUSBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';

private:
    struct MoveRecord {
        int x;
        int y;
        char symbol;
        int points_gained;
    };

    int score_s = 0;
    int score_u = 0;
    std::vector<MoveRecord> move_history;

    /// Counts how many "S-U-S" lines passing through (x, y) are currently complete.
    int count_sus_through(int x, int y) const;

    /// Adds or subtracts `delta` points for `sym` ('S' or 'U').
    void adjust_score(char sym, int delta);

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
    int get_score_s() const { return score_s; }
    int get_score_u() const { return score_u; }
};

/**
 * @brief Exact Minimax Smart AI player for SUS.
 *
 * Searches the full remaining 3x3 game tree on cloned board states with
 * memoization over board configurations to maximize (AI score - Opponent score).
 */
class SUSSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int STATE_SPACE = 19683; // 3^9 possible 3x3 board states

    char opponent_symbol() const;
    static int encode_board(const bgf::Board<char>& board);
    int minimax(SUSBoard& sim_board, bool is_maximizing, std::vector<int>& memo) const;

public:
    SUSSmartPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for SUS (displays the 3x3 grid and live S/U scores).
 */
class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    const SUSBoard* sus_board = nullptr;

public:
    explicit SUSConsoleUI(const SUSBoard* board_ptr = nullptr);

    void set_board_ptr(const SUSBoard* board_ptr);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
