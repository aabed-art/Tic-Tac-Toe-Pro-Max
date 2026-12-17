#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

/**
 * @brief Word Tic-Tac-Toe (3x3).
 * Players place one letter on an empty cell to form a valid 3-letter word.
 * First to form a valid word horizontally/vertically/diagonally wins.
 * Dictionary loaded from dic.txt.
 */
class WordBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';

    WordBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool forms_valid_word() const;
    static bool is_letter(char c);
    static char to_upper_char(char c);
    bool is_valid_word(const std::string& w) const;
    const std::unordered_set<std::string>& dictionary() const { return dict_; }

private:
    std::unordered_set<std::string> dict_;
    bool last_move_formed_word_ = false;
    void load_dictionary();
    std::string get_line3(int r0,int c0,int r1,int c1,int r2,int c2) const;
};

class WordSmartPlayer : public bgf::Player<char> {
public:
    WordSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
private:
    char opponent_symbol() const;
    int minimax(WordBoard& b, int depth, bool maximizing, int alpha, int beta) const;
    int evaluate(const WordBoard& b) const;
    static constexpr int MAX_DEPTH = 4; // branching factor is large (cells*letters)
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
