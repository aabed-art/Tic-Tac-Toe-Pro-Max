#include "FourByFour_Game.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace {
constexpr int DR[4] = {-1, 1, 0, 0};
constexpr int DC[4] = {0, 0, -1, 1};
}

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, BLANK) {
    // Initial positions per assignment:
    // Row 0: O X O X (top) ; Row 3: X O X O (bottom)
    board[0] = { 'O', 'X', 'O', 'X' };
    board[1] = { BLANK, BLANK, BLANK, BLANK };
    board[2] = { BLANK, BLANK, BLANK, BLANK };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    int fx = move.get_origin()->first;
    int fy = move.get_origin()->second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[fx][fy] != sym) return false;
    if (board[tx][ty] != BLANK) return false;
    int man = std::abs(fx - tx) + std::abs(fy - ty);
    if (man != 1) return false; // adjacent horizontal/vertical only
    board[tx][ty] = sym;
    board[fx][fy] = BLANK;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    int fx = move.get_origin()->first;
    int fy = move.get_origin()->second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != BLANK) return false;
    board[fx][fy] = sym;
    board[tx][ty] = BLANK;
    --n_moves;
    return true;
}

bool FourByFourBoard::has_three_in_row(char sym) const {
    // rows
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r][c+1] == sym && board[r][c+2] == sym) return true;
        }
    }
    // cols
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym && board[r+1][c] == sym && board[r+2][c] == sym) return true;
        }
    }
    // diagonals down-right
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r+1][c+1] == sym && board[r+2][c+2] == sym) return true;
        }
    }
    // diagonals down-left
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == sym && board[r+1][c-1] == sym && board[r+2][c-2] == sym) return true;
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    // draw if no legal moves for either side and no win (rare). Also guard against long loops.
    // We'll treat as draw when n_moves is very high without win.
    if (has_three_in_row('X') || has_three_in_row('O')) return false;
    // if both players have no moves -> draw
    auto mx = const_cast<FourByFourBoard*>(this)->get_valid_moves('X');
    auto mo = const_cast<FourByFourBoard*>(this)->get_valid_moves('O');
    return mx.empty() && mo.empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(16);
    if (has_three_in_row('X') || has_three_in_row('O')) return moves;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            for (int k = 0; k < 4; ++k) {
                int nr = r + DR[k], nc = c + DC[k];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

// ==================== Smart Player ====================

FourByFourSmartPlayer::FourByFourSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourByFourSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourSmartPlayer::evaluate(const FourByFourBoard& b) const {
    char me = this->symbol;
    char opp = opponent_symbol();
    if (b.has_three_in_row(me)) return 10000;
    if (b.has_three_in_row(opp)) return -10000;
    int score = 0;
    auto evalLine = [&](char a, char c, char d) {
        int m=0,o=0,e=0;
        for (char ch : {a,c,d}) { if (ch==me) ++m; else if (ch==opp) ++o; else ++e; }
        if (m>0 && o>0) return 0;
        if (m==2 && e==1) return 10;
        if (m==1 && e==2) return 1;
        if (o==2 && e==1) return -12;
        if (o==1 && e==2) return -1;
        return 0;
    };
    for (int r=0;r<4;++r) for (int c=0;c<=1;++c) score += evalLine(b.get_cell(r,c),b.get_cell(r,c+1),b.get_cell(r,c+2));
    for (int c=0;c<4;++c) for (int r=0;r<=1;++r) score += evalLine(b.get_cell(r,c),b.get_cell(r+1,c),b.get_cell(r+2,c));
    for (int r=0;r<=1;++r) for (int c=0;c<=1;++c) score += evalLine(b.get_cell(r,c),b.get_cell(r+1,c+1),b.get_cell(r+2,c+2));
    for (int r=0;r<=1;++r) for (int c=2;c<4;++c) score += evalLine(b.get_cell(r,c),b.get_cell(r+1,c-1),b.get_cell(r+2,c-2));
    // center control
    for (int r=1;r<=2;++r) for (int c=1;c<=2;++c) {
        if (b.get_cell(r,c)==me) score+=2; else if (b.get_cell(r,c)==opp) score-=2;
    }
    return score;
}

int FourByFourSmartPlayer::minimax(FourByFourBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    char me = this->symbol;
    char opp = opponent_symbol();
    if (b.has_three_in_row(me)) return 10000 + depth;
    if (b.has_three_in_row(opp)) return -10000 - depth;
    if (depth == 0) return evaluate(b);
    char sym = maximizing ? me : opp;
    auto moves = b.get_valid_moves(sym);
    if (moves.empty()) return evaluate(b);
    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            b.update_board(m);
            int val = minimax(b, depth - 1, alpha, beta, false);
            b.undo_move(m);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            b.update_board(m);
            int val = minimax(b, depth - 1, alpha, beta, true);
            b.undo_move(m);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<FourByFourBoard*>(cloned.get());
    if (!sim) return std::nullopt;
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    // immediate win
    for (const auto& m : moves) {
        sim->update_board(m);
        bool win = sim->has_three_in_row(this->symbol);
        sim->undo_move(m);
        if (win) return m;
    }

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best = moves.front();
    int alpha = std::numeric_limits<int>::min() / 2;
    int beta = std::numeric_limits<int>::max() / 2;
    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, MAX_DEPTH - 1, alpha, beta, false);
        sim->undo_move(m);
        if (score > bestScore) { bestScore = score; best = m; }
        alpha = std::max(alpha, bestScore);
    }
    return best;
}

// ==================== Console UI ====================

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<FourByFourSmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create("Player X", 'X'), create("Player O", 'O') };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") move a token.\n";
    std::cout << "Enter: from_row from_col to_row to_col (0-3): ";
    int fr, fc, tr, tc;
    if (!(std::cin >> fr >> fc >> tr >> tc)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    if (fr < 0 || fr > 3 || fc < 0 || fc > 3 || tr < 0 || tr > 3 || tc < 0 || tc > 3) return std::nullopt;
    return bgf::Move<char>(tr, tc, player.get_symbol(), fr, fc);
}
