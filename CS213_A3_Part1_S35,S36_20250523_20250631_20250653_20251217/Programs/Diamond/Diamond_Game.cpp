/**
 * @file Diamond_Game.cpp
 * @brief Implementation of DiamondBoard, DiamondSmartPlayer, and DiamondConsoleUI.
 */

#include "Diamond_Game.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <utility>

namespace {

constexpr std::array<std::pair<int, int>, 4> DIRECTIONS = {{
    { 0, 1 },  // Horizontal
    { 1, 0 },  // Vertical
    { 1, 1 },  // Main diagonal
    { 1, -1 }  // Anti-diagonal
}};

} // namespace

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(GRID_SIZE, GRID_SIZE, OUTSIDE) {
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            if (is_diamond_cell(r, c)) {
                board[r][c] = BLANK;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int x, int y) {
    if (x < 0 || x >= GRID_SIZE || y < 0 || y >= GRID_SIZE) {
        return false;
    }
    return std::abs(x - CENTER) + std::abs(y - CENTER) <= CENTER;
}

bool DiamondBoard::has_diamond_win(char sym) const {
    if (sym != 'X' && sym != 'O') {
        return false;
    }

    std::array<bool, 4> has_len3{ false, false, false, false };
    std::array<bool, 4> has_len4{ false, false, false, false };

    for (int d = 0; d < 4; ++d) {
        const int dr = DIRECTIONS[d].first;
        const int dc = DIRECTIONS[d].second;

        for (int r = 0; r < GRID_SIZE; ++r) {
            for (int c = 0; c < GRID_SIZE; ++c) {
                if (!is_diamond_cell(r, c) || board[r][c] != sym) {
                    continue;
                }

                // Check 3 consecutive marks starting at (r, c)
                int r2 = r + 2 * dr;
                int c2 = c + 2 * dc;
                if (is_diamond_cell(r2, c2) &&
                    board[r + dr][c + dc] == sym &&
                    board[r2][c2] == sym) {
                    has_len3[d] = true;

                    // Extend to 4 consecutive marks if in diamond
                    int r3 = r + 3 * dr;
                    int c3 = c + 3 * dc;
                    if (is_diamond_cell(r3, c3) && board[r3][c3] == sym) {
                        has_len4[d] = true;
                    }
                }
            }
        }
    }

    for (int d3 = 0; d3 < 4; ++d3) {
        if (!has_len3[d3]) continue;
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d3 != d4 && has_len4[d4]) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_diamond_cell(x, y) || (sym != 'X' && sym != 'O')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_diamond_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return has_diamond_win(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == TOTAL_CELLS && !has_diamond_win('X') && !has_diamond_win('O');
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if ((symbol != 'X' && symbol != 'O') || n_moves >= TOTAL_CELLS ||
        has_diamond_win('X') || has_diamond_win('O')) {
        return moves;
    }

    moves.reserve(TOTAL_CELLS - n_moves);
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            if (is_diamond_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondSmartPlayer ====================

DiamondSmartPlayer::DiamondSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondSmartPlayer::score_player_position(
    const DiamondBoard& sim_board,
    char sym,
    char opp) const {
    std::array<bool, 4> has_len3{ false, false, false, false };
    std::array<bool, 4> has_len4{ false, false, false, false };
    std::array<int, 4> dir_threat3{ 0, 0, 0, 0 };
    std::array<int, 4> dir_threat4{ 0, 0, 0, 0 };

    int score = 0;

    for (int d = 0; d < 4; ++d) {
        const int dr = DIRECTIONS[d].first;
        const int dc = DIRECTIONS[d].second;

        for (int r = 0; r < DiamondBoard::GRID_SIZE; ++r) {
            for (int c = 0; c < DiamondBoard::GRID_SIZE; ++c) {
                if (!DiamondBoard::is_diamond_cell(r, c)) continue;

                // Evaluate 3-cell window
                const int r2 = r + 2 * dr;
                const int c2 = c + 2 * dc;
                if (DiamondBoard::is_diamond_cell(r2, c2)) {
                    int mine = 0;
                    int blocked = 0;
                    for (int k = 0; k < 3; ++k) {
                        char ch = sim_board.get_cell(r + k * dr, c + k * dc);
                        if (ch == sym) ++mine;
                        else if (ch == opp) ++blocked;
                    }
                    if (blocked == 0) {
                        if (mine == 3) {
                            has_len3[d] = true;
                            dir_threat3[d] += 60;
                        }
                        else if (mine == 2) {
                            dir_threat3[d] += 18;
                        }
                        else if (mine == 1) {
                            dir_threat3[d] += 3;
                        }
                    }
                }

                // Evaluate 4-cell window
                const int r3 = r + 3 * dr;
                const int c3 = c + 3 * dc;
                if (DiamondBoard::is_diamond_cell(r3, c3)) {
                    int mine = 0;
                    int blocked = 0;
                    for (int k = 0; k < 4; ++k) {
                        char ch = sim_board.get_cell(r + k * dr, c + k * dc);
                        if (ch == sym) ++mine;
                        else if (ch == opp) ++blocked;
                    }
                    if (blocked == 0) {
                        if (mine == 4) {
                            has_len4[d] = true;
                            dir_threat4[d] += 160;
                        }
                        else if (mine == 3) {
                            dir_threat4[d] += 55;
                        }
                        else if (mine == 2) {
                            dir_threat4[d] += 14;
                        }
                        else if (mine == 1) {
                            dir_threat4[d] += 2;
                        }
                    }
                }
            }
        }

        score += dir_threat3[d] + dir_threat4[d];
    }

    // Synergy bonus: completing a 4-line or 3-line amplifies threats in other directions
    for (int d = 0; d < 4; ++d) {
        if (has_len4[d]) {
            for (int other = 0; other < 4; ++other) {
                if (other != d) {
                    score += dir_threat3[other] * 2;
                }
            }
        }
        if (has_len3[d]) {
            for (int other = 0; other < 4; ++other) {
                if (other != d) {
                    score += dir_threat4[other];
                }
            }
        }
    }

    // Slight preference for central diamond cells (more intersecting lines)
    for (int r = 0; r < DiamondBoard::GRID_SIZE; ++r) {
        for (int c = 0; c < DiamondBoard::GRID_SIZE; ++c) {
            if (DiamondBoard::is_diamond_cell(r, c) && sim_board.get_cell(r, c) == sym) {
                int dist = std::abs(r - DiamondBoard::CENTER) + std::abs(c - DiamondBoard::CENTER);
                score += (DiamondBoard::CENTER - dist) * 2;
            }
        }
    }

    return score;
}

int DiamondSmartPlayer::evaluate_board(const DiamondBoard& sim_board) const {
    const char ai_sym = this->symbol;
    const char opp_sym = opponent_symbol();
    return score_player_position(sim_board, ai_sym, opp_sym) -
           score_player_position(sim_board, opp_sym, ai_sym);
}

std::vector<bgf::Move<char>> DiamondSmartPlayer::order_moves(
    const DiamondBoard& sim_board,
    const std::vector<bgf::Move<char>>& moves) const {
    std::vector<std::pair<int, bgf::Move<char>>> scored;
    scored.reserve(moves.size());

    for (const auto& m : moves) {
        int r = m.get_x();
        int c = m.get_y();
        int center_dist = std::abs(r - DiamondBoard::CENTER) + std::abs(c - DiamondBoard::CENTER);
        int priority = (DiamondBoard::CENTER - center_dist) * 4;

        // Prioritize cells adjacent to already-placed marks for tighter pruning
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;
                int nr = r + dr;
                int nc = c + dc;
                if (DiamondBoard::is_diamond_cell(nr, nc)) {
                    char ch = sim_board.get_cell(nr, nc);
                    if (ch == this->symbol) priority += 6;
                    else if (ch != DiamondBoard::BLANK) priority += 4;
                }
            }
        }
        scored.emplace_back(priority, m);
    }

    std::sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    std::vector<bgf::Move<char>> ordered;
    ordered.reserve(scored.size());
    for (const auto& entry : scored) {
        ordered.push_back(entry.second);
    }
    return ordered;
}

int DiamondSmartPlayer::alphabeta(
    DiamondBoard& sim_board,
    int depth,
    int alpha,
    int beta,
    bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) {
        return WIN_SCORE - depth;
    }
    if (sim_board.is_win(opp_probe)) {
        return depth - WIN_SCORE;
    }
    if (sim_board.is_draw(self_probe)) {
        return 0;
    }
    if (depth >= MAX_DEPTH) {
        return evaluate_board(sim_board);
    }

    const char active_sym = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = order_moves(sim_board, sim_board.get_valid_moves(active_sym));
    if (moves.empty()) {
        return 0;
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::max(best, alphabeta(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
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
            best = std::min(best, alphabeta(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (alpha >= beta) {
                break;
            }
        }
        return best;
    }
}

std::optional<bgf::Move<char>> DiamondSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<DiamondBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = order_moves(*sim_board, sim_board->get_valid_moves(this->symbol));
    if (candidates.empty()) return std::nullopt;

    // Immediate winning move shortcut
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        bool wins_now = sim_board->is_win(self_probe);
        sim_board->undo_move(move);
        if (wins_now) {
            return move;
        }
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(
            *sim_board,
            1,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(),
            false
        );
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != DiamondBoard::GRID_SIZE || matrix[0].size() != DiamondBoard::GRID_SIZE) {
        bgf::ConsoleUI<char>::display_board_matrix(matrix);
        return;
    }

    std::cout << "\n  Diamond Tic-Tac-Toe (Complete a line of 3 AND a line of 4 in different directions)\n";
    std::cout << "\n       0   1   2   3   4   5   6\n";

    for (int r = 0; r < DiamondBoard::GRID_SIZE; ++r) {
        const int dist = std::abs(r - DiamondBoard::CENTER);
        const int min_c = dist;
        const int max_c = DiamondBoard::GRID_SIZE - 1 - dist;

        std::cout << "  " << r << "  ";
        for (int c = 0; c < min_c; ++c) {
            std::cout << "    ";
        }
        std::cout << "[ ";
        for (int c = min_c; c <= max_c; ++c) {
            char ch = matrix[r][c];
            std::cout << (ch == DiamondBoard::BLANK ? '.' : ch);
            if (c < max_c) {
                std::cout << " | ";
            }
        }
        std::cout << " ]\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondSmartPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) inside diamond [0 to 6]: ";

    while (!(std::cin >> x >> y) || !DiamondBoard::is_diamond_cell(x, y)) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond coordinates. Enter row and col inside the diamond [0 to 6]: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
