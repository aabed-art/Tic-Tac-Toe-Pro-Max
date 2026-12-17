#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Pyramid Tic-Tac-Toe.
 * Pyramid shape mapped into a 3x5 grid:
 *   Row 0: ..#..  (only col2 valid)
 *   Row 1: .###.  (cols 1-3)
 *   Row 2: #####  (cols 0-4)
 * Invalid cells are marked '#'.
 */
class PyramidBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';
    static constexpr char INVALID = '#';

    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    static bool is_valid_cell(int r, int c);
    bool has_three_in_row(char sym) const;
};

class PyramidSmartPlayer : public bgf::Player<char> {
public:
    PyramidSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
private:
    char opponent_symbol() const;
    int minimax(PyramidBoard& b, int depth, bool maximizing, int alpha, int beta) const;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
