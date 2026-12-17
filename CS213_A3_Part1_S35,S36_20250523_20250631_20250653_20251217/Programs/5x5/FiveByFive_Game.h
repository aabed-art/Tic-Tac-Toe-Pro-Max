#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief 5x5 Tic-Tac-Toe (count 3-in-a-row sequences).
 * Players alternate placing X/O on a 5x5 grid until only one square remains empty (24 moves total).
 * Winner is the player with the most 3-in-a-row sequences (rows, cols, diagonals).
 */
class FiveByFiveBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';
    static constexpr int N = 5;

    FiveByFiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int count_three_in_rows(char sym) const;
    int score_for(char sym) const { return count_three_in_rows(sym); }
    char opponent_of(char sym) const { return (sym == 'X') ? 'O' : 'X'; }
};

class FiveByFiveSmartPlayer : public bgf::Player<char> {
public:
    FiveByFiveSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
private:
    char opponent_symbol() const;
    int evaluate(const FiveByFiveBoard& b) const;
    int minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool maximizing) const;
    static constexpr int MAX_DEPTH = 4;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
