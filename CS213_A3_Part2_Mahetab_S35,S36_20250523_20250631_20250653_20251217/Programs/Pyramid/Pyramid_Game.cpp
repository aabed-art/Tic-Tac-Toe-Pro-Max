#include "Pyramid_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, INVALID) {
    for (int r=0;r<3;++r) for(int c=0;c<5;++c) board[r][c] = INVALID;
    board[0][2] = BLANK;
    board[1][1] = BLANK; board[1][2] = BLANK; board[1][3] = BLANK;
    for (int c=0;c<5;++c) board[2][c] = BLANK;
}

bool PyramidBoard::is_valid_cell(int r, int c) {
    if (r==0) return c==2;
    if (r==1) return c>=1 && c<=3;
    if (r==2) return c>=0 && c<=4;
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x=move.get_x(), y=move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x,y) || !is_valid_cell(x,y)) return false;
    if (board[x][y] != BLANK) return false;
    if (sym!='X' && sym!='O') return false;
    board[x][y]=sym; ++n_moves; return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x=move.get_x(), y=move.get_y();
    if (!in_bounds(x,y) || !is_valid_cell(x,y)) return false;
    if (board[x][y] == BLANK || board[x][y] == INVALID) return false;
    board[x][y]=BLANK; --n_moves; return true;
}

bool PyramidBoard::has_three_in_row(char sym) const {
    // explicit valid 3-in-a-row lines in the pyramid
    static const int lines[][6] = {
        {1,1,1,2,1,3}, // middle horizontal
        {2,0,2,1,2,2}, {2,1,2,2,2,3}, {2,2,2,3,2,4}, // bottom horizontals
        {0,2,1,2,2,2}, // center vertical
        {0,2,1,1,2,0}, // left diagonal
        {0,2,1,3,2,4}, // right diagonal
    };
    for (auto &ln : lines) {
        if (board[ln[0]][ln[1]]==sym && board[ln[2]][ln[3]]==sym && board[ln[4]][ln[5]]==sym) return true;
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    if (has_three_in_row('X') || has_three_in_row('O')) return false;
    for (int r=0;r<3;++r) for(int c=0;c<5;++c) if (is_valid_cell(r,c) && board[r][c]==BLANK) return false;
    return !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (has_three_in_row('X') || has_three_in_row('O')) return moves;
    for (int r=0;r<3;++r) for(int c=0;c<5;++c)
        if (is_valid_cell(r,c) && board[r][c]==BLANK) moves.emplace_back(r,c,symbol);
    std::sort(moves.begin(), moves.end(), [](auto &a, auto &b){
        auto score=[&](const bgf::Move<char>& m){ int dr=m.get_x()-1; int dc=m.get_y()-2; return dr*dr+dc*dc; };
        return score(a) < score(b);
    });
    return moves;
}

// ==================== Smart Player ====================

PyramidSmartPlayer::PyramidSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char PyramidSmartPlayer::opponent_symbol() const { return (this->symbol=='X')?'O':'X'; }

int PyramidSmartPlayer::minimax(PyramidBoard& b, int depth, bool maximizing, int alpha, int beta) const {
    char me = this->symbol; char opp = opponent_symbol();
    if (b.has_three_in_row(me)) return 10 - depth;
    if (b.has_three_in_row(opp)) return depth - 10;
    bool full = true;
    for (int r=0;r<3 && full;++r) for(int c=0;c<5;++c) if (PyramidBoard::is_valid_cell(r,c) && b.get_cell(r,c)==PyramidBoard::BLANK) { full=false; break; }
    if (full) return 0;

    char sym = maximizing ? me : opp;
    auto moves = b.get_valid_moves(sym);
    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (auto &m : moves) {
            b.update_board(m);
            best = std::max(best, minimax(b, depth+1, false, alpha, beta));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (auto &m : moves) {
            b.update_board(m);
            best = std::min(best, minimax(b, depth+1, true, alpha, beta));
            b.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> PyramidSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<PyramidBoard*>(cloned.get());
    if (!sim) return std::nullopt;
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;
    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best = moves.front();
    for (auto &m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 0, false, std::numeric_limits<int>::min()/2, std::numeric_limits<int>::max()/2);
        sim->undo_move(m);
        if (score > bestScore) { bestScore = score; best = m; }
    }
    return best;
}

// ==================== Console UI ====================

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(2) {}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Pyramid Tic-Tac-Toe\n";
    std::cout << "        [ " << matrix[0][2] << " ] (0,2)\n";
    std::cout << "      -------------\n";
    std::cout << "    [ " << matrix[1][1] << " ] [ " << matrix[1][2] << " ] [ " << matrix[1][3] << " ]  (1,1-3)\n";
    std::cout << "  -------------------------\n";
    std::cout << "[ " << matrix[2][0] << " ] [ " << matrix[2][1] << " ] [ " << matrix[2][2] << " ] [ " << matrix[2][3] << " ] [ " << matrix[2][4] << " ] (2,0-4)\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<PyramidSmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create("Player X", 'X'), create("Player O", 'O') };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") enter row col: ";
    if (!(std::cin >> r >> c)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    if (!PyramidBoard::is_valid_cell(r, c)) return std::nullopt;
    return bgf::Move<char>(r, c, player.get_symbol());
}
