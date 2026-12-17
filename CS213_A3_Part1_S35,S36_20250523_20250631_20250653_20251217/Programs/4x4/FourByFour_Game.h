#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Board for 4x4 Tic-Tac-Toe (moving tokens).
 *
 * 4x4 grid. Each player starts with 4 tokens:
 *   Row 0: O X O X
 *   Row 3: X O X O
 * Players move one of their tokens to an adjacent (up/down/left/right) empty cell.
 * First to align 3 of their tokens in a row, column, or diagonal wins.
 */
class FourByFourBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';

    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_three_in_row(char sym) const;
};

class FourByFourSmartPlayer : public bgf::Player<char> {
public:
    FourByFourSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;

private:
    char opponent_symbol() const;
    int evaluate(const FourByFourBoard& b) const;
    int minimax(FourByFourBoard& b, int depth, int alpha, int beta, bool maximizing) const;
    static constexpr int MAX_DEPTH = 6;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
