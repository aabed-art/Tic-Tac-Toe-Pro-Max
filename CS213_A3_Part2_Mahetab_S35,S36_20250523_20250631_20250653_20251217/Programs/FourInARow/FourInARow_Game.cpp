/**
 * @file FourInARow_Game.cpp
 * @brief Implementation of FourInARowBoard, FourInARowSmartPlayer, and FourInARowConsoleUI.
 */

#include "FourInARow_Game.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <utility>

namespace {

// Center-out column order greatly improves Alpha-Beta pruning in Connect Four.
constexpr std::array<int, FourInARowBoard::COLS> CENTER_OUT_COLS = { 3, 2, 4, 1, 5, 0, 6 };

} // namespace

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(ROWS, COLS, BLANK) {
}

int FourInARowBoard::get_lowest_empty_row(int col) const {
    if (col < 0 || col >= COLS) {
        return -1;
    }
    for (int r = ROWS - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) {
            return r;
        }
    }
    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || (sym != 'X' && sym != 'O')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }
    // Enforce gravity / lowest-available-square rule in column y.
    if (x != get_lowest_empty_row(y)) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }
    // Only the top-most occupied cell in column y can be undone.
    if (x > 0 && board[x - 1][y] != BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInARowBoard::has_four_in_row(char sym) const {
    static constexpr int dr[4] = { 0, 1, 1, 1 };
    static constexpr int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (board[r][c] != sym) continue;

            for (int d = 0; d < 4; ++d) {
                int end_r = r + dr[d] * (WIN_LENGTH - 1);
                int end_c = c + dc[d] * (WIN_LENGTH - 1);
                if (!in_bounds(end_r, end_c)) continue;

                bool ok = true;
                for (int k = 1; k < WIN_LENGTH; ++k) {
                    if (board[r + dr[d] * k][c + dc[d] * k] != sym) {
                        ok = false;
                        break;
                    }
                }
                if (ok) return true;
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    if (sym != 'X' && sym != 'O') {
        return false;
    }
    return has_four_in_row(sym);
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == ROWS * COLS && !has_four_in_row('X') && !has_four_in_row('O');
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if ((symbol != 'X' && symbol != 'O') || has_four_in_row('X') || has_four_in_row('O')) {
        return moves;
    }

    moves.reserve(COLS);
    for (int col : CENTER_OUT_COLS) {
        int row = get_lowest_empty_row(col);
        if (row != -1) {
            moves.emplace_back(row, col, symbol);
        }
    }
    return moves;
}

// ==================== FourInARowSmartPlayer ====================

FourInARowSmartPlayer::FourInARowSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowSmartPlayer::evaluate_window(char c0, char c1, char c2, char c3,
                                           char ai_sym, char opp_sym) const {
    const std::array<char, 4> cells = { c0, c1, c2, c3 };
    int ai_count = 0;
    int opp_count = 0;
    int empty_count = 0;

    for (char ch : cells) {
        if (ch == ai_sym) ++ai_count;
        else if (ch == opp_sym) ++opp_count;
        else ++empty_count;
    }

    if (ai_count > 0 && opp_count > 0) {
        return 0; // Blocked window cannot produce 4-in-a-row for either side
    }
    if (ai_count == 4) return WIN_SCORE;
    if (opp_count == 4) return -WIN_SCORE;

    if (ai_count == 3 && empty_count == 1) return 50;
    if (ai_count == 2 && empty_count == 2) return 10;
    if (ai_count == 1 && empty_count == 3) return 1;

    if (opp_count == 3 && empty_count == 1) return -80;
    if (opp_count == 2 && empty_count == 2) return -12;
    if (opp_count == 1 && empty_count == 3) return -1;

    return 0;
}

int FourInARowSmartPlayer::evaluate_board(const FourInARowBoard& sim_board) const {
    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();
    int score = 0;

    // Reward center column control (col 3 participates in the most winning lines).
    const int center_col = FourInARowBoard::COLS / 2;
    for (int r = 0; r < FourInARowBoard::ROWS; ++r) {
        char ch = sim_board.get_cell(r, center_col);
        if (ch == ai_sym) score += 3;
        else if (ch == opp_sym) score -= 3;
    }

    // Evaluate all horizontal 4-cell windows
    for (int r = 0; r < FourInARowBoard::ROWS; ++r) {
        for (int c = 0; c <= FourInARowBoard::COLS - 4; ++c) {
            score += evaluate_window(
                sim_board.get_cell(r, c),
                sim_board.get_cell(r, c + 1),
                sim_board.get_cell(r, c + 2),
                sim_board.get_cell(r, c + 3),
                ai_sym, opp_sym);
        }
    }

    // Evaluate all vertical 4-cell windows
    for (int c = 0; c < FourInARowBoard::COLS; ++c) {
        for (int r = 0; r <= FourInARowBoard::ROWS - 4; ++r) {
            score += evaluate_window(
                sim_board.get_cell(r, c),
                sim_board.get_cell(r + 1, c),
                sim_board.get_cell(r + 2, c),
                sim_board.get_cell(r + 3, c),
                ai_sym, opp_sym);
        }
    }

    // Evaluate all main-diagonal (down-right) 4-cell windows
    for (int r = 0; r <= FourInARowBoard::ROWS - 4; ++r) {
        for (int c = 0; c <= FourInARowBoard::COLS - 4; ++c) {
            score += evaluate_window(
                sim_board.get_cell(r, c),
                sim_board.get_cell(r + 1, c + 1),
                sim_board.get_cell(r + 2, c + 2),
                sim_board.get_cell(r + 3, c + 3),
                ai_sym, opp_sym);
        }
    }

    // Evaluate all anti-diagonal (down-left) 4-cell windows
    for (int r = 0; r <= FourInARowBoard::ROWS - 4; ++r) {
        for (int c = 3; c < FourInARowBoard::COLS; ++c) {
            score += evaluate_window(
                sim_board.get_cell(r, c),
                sim_board.get_cell(r + 1, c - 1),
                sim_board.get_cell(r + 2, c - 2),
                sim_board.get_cell(r + 3, c - 3),
                ai_sym, opp_sym);
        }
    }

    return score;
}

int FourInARowSmartPlayer::alphabeta(FourInARowBoard& sim_board, int depth,
                                     int alpha, int beta, bool is_maximizing) const {
    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();

    if (sim_board.has_four_in_row(ai_sym)) {
        return WIN_SCORE + depth;
    }
    if (sim_board.has_four_in_row(opp_sym)) {
        return -(WIN_SCORE + depth);
    }
    if (sim_board.get_n_moves() == FourInARowBoard::ROWS * FourInARowBoard::COLS) {
        return 0;
    }
    if (depth == 0) {
        return evaluate_board(sim_board);
    }

    const char active_sym = is_maximizing ? ai_sym : opp_sym;
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(active_sym);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int val = alphabeta(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(move);

            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (alpha >= beta) {
                break;
            }
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int val = alphabeta(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(move);

            best = std::min(best, val);
            beta = std::min(beta, best);
            if (alpha >= beta) {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourInARowSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<FourInARowBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // Immediate win check at the root
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        bool wins_now = sim_board->has_four_in_row(this->symbol);
        sim_board->undo_move(move);
        if (wins_now) {
            return move;
        }
    }

    int alpha = std::numeric_limits<int>::min() / 2;
    const int beta = std::numeric_limits<int>::max() / 2;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(*sim_board, MAX_DEPTH - 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI(const FourInARowBoard* board_ptr)
    : bgf::ConsoleUI<char>(3), connect_board(board_ptr) {
}

void FourInARowConsoleUI::set_board_ptr(const FourInARowBoard* board_ptr) {
    connect_board = board_ptr;
}

void FourInARowConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Four-in-a-Row (6x7 Grid - Connect 4 marks in a row)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowSmartPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter column [0 to 6]: ";

    while (!(std::cin >> col) || col < 0 || col >= FourInARowBoard::COLS) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    const auto* board_ptr = connect_board
        ? connect_board
        : dynamic_cast<const FourInARowBoard*>(player.get_board_ptr());

    int row = board_ptr ? board_ptr->get_lowest_empty_row(col) : -1;
    return bgf::Move<char>(row, col, player.get_symbol());
}
