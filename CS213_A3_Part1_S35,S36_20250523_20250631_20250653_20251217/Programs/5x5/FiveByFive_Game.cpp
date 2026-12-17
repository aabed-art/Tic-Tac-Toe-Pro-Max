#include "FiveByFive_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(N, N, BLANK) {}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;
    if (n_moves >= 24) return false; // only 24 moves total; last square stays empty
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int FiveByFiveBoard::count_three_in_rows(char sym) const {
    int count = 0;
    // horizontal
    for (int r = 0; r < N; ++r)
        for (int c = 0; c <= N - 3; ++c)
            if (board[r][c] == sym && board[r][c+1] == sym && board[r][c+2] == sym) ++count;
    // vertical
    for (int c = 0; c < N; ++c)
        for (int r = 0; r <= N - 3; ++r)
            if (board[r][c] == sym && board[r+1][c] == sym && board[r+2][c] == sym) ++count;
    // diag down-right
    for (int r = 0; r <= N - 3; ++r)
        for (int c = 0; c <= N - 3; ++c)
            if (board[r][c] == sym && board[r+1][c+1] == sym && board[r+2][c+2] == sym) ++count;
    // diag down-left
    for (int r = 0; r <= N - 3; ++r)
        for (int c = 2; c < N; ++c)
            if (board[r][c] == sym && board[r+1][c-1] == sym && board[r+2][c-2] == sym) ++count;
    return count;
}

bool FiveByFiveBoard::game_is_over(const bgf::Player<char>& /*player*/) const {
    // 24 moves made => one square left empty
    return n_moves >= 24;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (!game_is_over(player)) return false;
    char s = player.get_symbol();
    char o = opponent_of(s);
    return count_three_in_rows(s) > count_three_in_rows(o);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (!game_is_over(player)) return false;
    char s = player.get_symbol();
    char o = opponent_of(s);
    return count_three_in_rows(s) < count_three_in_rows(o);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (!game_is_over(player)) return false;
    char s = player.get_symbol();
    char o = opponent_of(s);
    return count_three_in_rows(s) == count_three_in_rows(o);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;
    moves.reserve(25 - n_moves);
    // simple heuristic ordering: center first
    static const int order[25][2] = {
        {2,2},{1,2},{2,1},{2,3},{3,2},{1,1},{1,3},{3,1},{3,3},
        {0,2},{2,0},{2,4},{4,2},{0,1},{0,3},{1,0},{1,4},{3,0},{3,4},{4,1},{4,3},
        {0,0},{0,4},{4,0},{4,4}
    };
    for (auto &p : order) {
        int r=p[0], c=p[1];
        if (board[r][c] == BLANK) moves.emplace_back(r, c, symbol);
    }
    return moves;
}

// ==================== Smart Player ====================

FiveByFiveSmartPlayer::FiveByFiveSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FiveByFiveSmartPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveSmartPlayer::evaluate(const FiveByFiveBoard& b) const {
    char me = this->symbol;
    char opp = opponent_symbol();
    int myScore = b.count_three_in_rows(me);
    int opScore = b.count_three_in_rows(opp);
    int val = (myScore - opScore) * 100;

    // potential lines: 2 of mine + 1 empty, etc.
    auto potential = [&](char sym) {
        int pot = 0;
        auto line = [&](char a, char c, char d) {
            int s=0,e=0,o=0;
            char other = (sym=='X')?'O':'X';
            for(char ch:{a,c,d}){ if(ch==sym)++s; else if(ch==other)++o; else ++e; }
            if (o==0 && s==2 && e==1) pot += 3;
            else if (o==0 && s==1 && e==2) pot += 1;
        };
        for (int r=0;r<5;++r) for(int c=0;c<=2;++c) line(b.get_cell(r,c),b.get_cell(r,c+1),b.get_cell(r,c+2));
        for (int c=0;c<5;++c) for(int r=0;r<=2;++r) line(b.get_cell(r,c),b.get_cell(r+1,c),b.get_cell(r+2,c));
        for (int r=0;r<=2;++r) for(int c=0;c<=2;++c) line(b.get_cell(r,c),b.get_cell(r+1,c+1),b.get_cell(r+2,c+2));
        for (int r=0;r<=2;++r) for(int c=2;c<5;++c) line(b.get_cell(r,c),b.get_cell(r+1,c-1),b.get_cell(r+2,c-2));
        return pot;
    };
    val += potential(me) - potential(opp);
    return val;
}

int FiveByFiveSmartPlayer::minimax(FiveByFiveBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    char me = this->symbol;
    char opp = opponent_symbol();
    if (b.get_n_moves() >= 24 || depth == 0) {
        // if game over, use exact score difference with big weight
        if (b.get_n_moves() >= 24) {
            int diff = b.count_three_in_rows(me) - b.count_three_in_rows(opp);
            if (diff > 0) return 100000 + diff;
            if (diff < 0) return -100000 + diff;
            return 0;
        }
        return evaluate(b);
    }
    char sym = maximizing ? me : opp;
    auto moves = b.get_valid_moves(sym);
    if (moves.empty()) return evaluate(b);

    // move ordering: prefer moves that increase immediate score
    std::vector<std::pair<int, bgf::Move<char>>> ordered;
    ordered.reserve(moves.size());
    for (auto &m : moves) {
        int before = b.count_three_in_rows(sym);
        b.update_board(m);
        int after = b.count_three_in_rows(sym);
        int gain = after - before;
        b.undo_move(m);
        ordered.push_back({gain, m});
    }
    std::sort(ordered.begin(), ordered.end(), [](auto &a, auto &b){ return a.first > b.first; });

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (auto &om : ordered) {
            b.update_board(om.second);
            int val = minimax(b, depth - 1, alpha, beta, false);
            b.undo_move(om.second);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (auto &om : ordered) {
            b.update_board(om.second);
            int val = minimax(b, depth - 1, alpha, beta, true);
            b.undo_move(om.second);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<FiveByFiveBoard*>(cloned.get());
    if (!sim) return std::nullopt;
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best = moves.front();
    int alpha = std::numeric_limits<int>::min() / 2;
    int beta = std::numeric_limits<int>::max() / 2;
    // deeper when fewer empty cells
    int depth = MAX_DEPTH;
    int empty = 25 - sim->get_n_moves();
    if (empty <= 10) depth = 6;
    for (const auto& m : moves) {
        // prefer immediate point gain
        int before = sim->count_three_in_rows(this->symbol);
        sim->update_board(m);
        int gain = sim->count_three_in_rows(this->symbol) - before;
        int score = gain * 50 + minimax(*sim, depth - 1, alpha, beta, false);
        sim->undo_move(m);
        if (score > bestScore) { bestScore = score; best = m; }
        alpha = std::max(alpha, bestScore);
    }
    return best;
}

// ==================== Console UI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<FiveByFiveSmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create("Player X", 'X'), create("Player O", 'O') };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") enter row col (0-4): ";
    if (!(std::cin >> x >> y)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    if (x < 0 || x >= 5 || y < 0 || y >= 5) return std::nullopt;
    return bgf::Move<char>(x, y, player.get_symbol());
}
