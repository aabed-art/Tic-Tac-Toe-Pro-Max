#pragma once

#include "BoardGame_Framework.h"

#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

class ObstacleBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr char OBSTACLE = '#';
    static constexpr int WIN_LENGTH = 4;

private:
    std::mt19937 rng;
    int round_moves = 0; // counts moves within the current round (0..2)

    bool has_four_in_row(char sym) const;
    void add_random_obstacles(int count);

public:
    explicit ObstacleBoard(unsigned int seed = std::random_device{}());

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class ObstacleConsoleUI : public bgf::ConsoleUI<char> {
private:
    bgf::PlayerType prompt_obstacle_player_type(const std::string& label);

public:
    ObstacleConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
