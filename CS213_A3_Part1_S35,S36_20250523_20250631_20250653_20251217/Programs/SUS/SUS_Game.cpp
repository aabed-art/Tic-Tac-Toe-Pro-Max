/**
 * @file SUS_Game.cpp
 * @brief Implementation of SUSBoard, SUSSmartPlayer, and SUSConsoleUI.
 */

#include "SUS_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

namespace {

constexpr int UNVISITED = std::numeric_limits<int>::min();

} // namespace

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_through(int x, int y) const {
    auto is_sus = [](char a, char b, char c) {
        return a == 'S' && b == 'U' && c == 'S';
    };

    int count = 0;

    // Row passing through (x, y)
    if (is_sus(board[x][0], board[x][1], board[x][2])) {
        ++count;
    }

    // Column passing through (x, y)
    if (is_sus(board[0][y], board[1][y], board[2][y])) {
        ++count;
    }

    // Main diagonal passing through (x, y)
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) {
        ++count;
    }

    // Anti-diagonal passing through (x, y)
    if (x + y == 2 && is_sus(board[0][2], board[1][1], board[2][0])) {
        ++count;
    }

    return count;
}

void SUSBoard::adjust_score(char sym, int delta) {
    if (sym == 'S') {
        score_s += delta;
    }
    else if (sym == 'U') {
        score_u += delta;
    }
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || (sym != 'S' && sym != 'U')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    // Because (x, y) was blank before this move, any S-U-S line passing through
    // (x, y) now was newly completed by this move.
    int gained = count_sus_through(x, y);
    adjust_score(sym, gained);
    move_history.push_back(MoveRecord{ x, y, sym, gained });
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    if (move_history.empty()) {
        return false;
    }

    const MoveRecord& last = move_history.back();
    if (last.x != move.get_x() || last.y != move.get_y() || last.symbol != move.get_symbol()) {
        return false;
    }

    board[last.x][last.y] = BLANK;
    --n_moves;
    adjust_score(last.symbol, -last.points_gained);
    move_history.pop_back();
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    char sym = player.get_symbol();
    if (sym == 'S') return score_s > score_u;
    if (sym == 'U') return score_u > score_s;
    return false;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    char sym = player.get_symbol();
    if (sym == 'S') return score_s < score_u;
    if (sym == 'U') return score_u < score_s;
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == 9 && score_s == score_u;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 9 || (symbol != 'S' && symbol != 'U')) {
        return moves;
    }

    moves.reserve(9 - n_moves);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return score_s;
    if (symbol == 'U') return score_u;
    return 0;
}

// ==================== SUSSmartPlayer ====================

SUSSmartPlayer::SUSSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSSmartPlayer::encode_board(const bgf::Board<char>& board) {
    int code = 0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char cell = board.get_cell(r, c);
            int digit = (cell == 'S') ? 1 : (cell == 'U' ? 2 : 0);
            code = code * 3 + digit;
        }
    }
    return code;
}

int SUSSmartPlayer::minimax(SUSBoard& sim_board, bool is_maximizing, std::vector<int>& memo) const {
    if (sim_board.get_n_moves() == 9) {
        return 0;
    }

    const int key = encode_board(sim_board);
    if (memo[key] != UNVISITED) {
        return memo[key];
    }

    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();
    const char active_sym = is_maximizing ? ai_sym : opp_sym;

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(active_sym);
    int best_future_diff = is_maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        int before_diff = sim_board.get_score(ai_sym) - sim_board.get_score(opp_sym);
        sim_board.update_board(move);
        int after_diff = sim_board.get_score(ai_sym) - sim_board.get_score(opp_sym);
        int delta = after_diff - before_diff;

        int value = delta + minimax(sim_board, !is_maximizing, memo);
        sim_board.undo_move(move);

        if (is_maximizing) {
            best_future_diff = std::max(best_future_diff, value);
        }
        else {
            best_future_diff = std::min(best_future_diff, value);
        }
    }

    memo[key] = best_future_diff;
    return best_future_diff;
}

std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<SUSBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    std::vector<int> memo(STATE_SPACE, UNVISITED);

    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        int before_diff = sim_board->get_score(ai_sym) - sim_board->get_score(opp_sym);
        sim_board->update_board(move);
        int after_diff = sim_board->get_score(ai_sym) - sim_board->get_score(opp_sym);
        int delta = after_diff - before_diff;

        int total_future_diff = delta + minimax(*sim_board, false, memo);
        sim_board->undo_move(move);

        if (total_future_diff > best_score) {
            best_score = total_future_diff;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI(const SUSBoard* board_ptr)
    : bgf::ConsoleUI<char>(3), sus_board(board_ptr) {
}

void SUSConsoleUI::set_board_ptr(const SUSBoard* board_ptr) {
    sus_board = board_ptr;
}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  SUS Game (Form 'S-U-S' sequences; most points at full board wins)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (sus_board != nullptr) {
        std::cout << "  Scores -> S: " << sus_board->get_score_s()
                  << " | U: " << sus_board->get_score_u() << "\n" << std::endl;
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSSmartPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (S)", 'S'),
        create_player("Player 2 (U)", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) [0 to 2]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
