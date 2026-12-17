/**
 * @file Infinity_Game.cpp
 * @brief Implementation of InfinityBoard and InfinityConsoleUI.
 */

#include "Infinity_Game.h"

#include <iostream>
#include <limits>
#include <utility>

// ==================== InfinityBoard ====================

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::has_three_in_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) ||
            (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)) {
            return true;
        }
    }
    return (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) ||
           (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym);
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || (sym != 'X' && sym != 'O')) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    active_marks.push_back(Mark{ x, y, sym });
    ++n_moves;

    std::optional<Mark> removed = std::nullopt;
    if (static_cast<int>(active_marks.size()) > MAX_ACTIVE_MARKS) {
        Mark oldest = active_marks.front();
        active_marks.pop_front();
        board[oldest.x][oldest.y] = BLANK;
        removed = oldest;
    }

    move_history.push_back(MoveRecord{ x, y, sym, removed });
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    if (move_history.empty()) {
        return false;
    }

    const MoveRecord& last = move_history.back();
    if (last.x != move.get_x() || last.y != move.get_y() || last.symbol != move.get_symbol()) {
        return false;
    }

    if (active_marks.empty()) {
        return false;
    }

    active_marks.pop_back();
    board[last.x][last.y] = BLANK;
    --n_moves;

    if (last.removed_oldest.has_value()) {
        const Mark& restored = *last.removed_oldest;
        board[restored.x][restored.y] = restored.symbol;
        active_marks.push_front(restored);
    }

    move_history.pop_back();
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    // With at most 6 active marks on a 9-cell grid, the board never fills.
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if ((symbol != 'X' && symbol != 'O') || has_three_in_row('X') || has_three_in_row('O')) {
        return moves;
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::optional<InfinityBoard::Mark> InfinityBoard::get_next_to_vanish() const {
    if (static_cast<int>(active_marks.size()) < MAX_ACTIVE_MARKS) {
        return std::nullopt;
    }
    return active_marks.front();
}

// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI(const InfinityBoard* board_ptr)
    : bgf::ConsoleUI<char>(3), infinity_board(board_ptr) {
}

void InfinityConsoleUI::set_board_ptr(const InfinityBoard* board_ptr) {
    infinity_board = board_ptr;
}


void InfinityConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Infinity Tic-Tac-Toe (After 6 moves, oldest mark vanishes each turn)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (infinity_board != nullptr) {
        auto next_vanish = infinity_board->get_next_to_vanish();
        if (next_vanish.has_value()) {
            std::cout << "  Next mark to vanish: '" << next_vanish->symbol
                      << "' at (" << next_vanish->x << ", " << next_vanish->y << ")\n\n";
        }
        else {
            std::cout << "  Active marks: " << infinity_board->get_active_mark_count()
                      << " / " << InfinityBoard::MAX_ACTIVE_MARKS << "\n\n";
        }
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<InfinitySmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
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

// ==================== InfinitySmartPlayer ====================

InfinitySmartPlayer::InfinitySmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char InfinitySmartPlayer::opponent_symbol() const { return (this->symbol == 'X') ? 'O' : 'X'; }

int InfinitySmartPlayer::evaluate(const InfinityBoard& b) const {
    char me = this->symbol; char opp = opponent_symbol();
    if (b.is_win(bgf::Player<char>("p", me, bgf::PlayerType::AI))) return 1000;
    if (b.is_win(bgf::Player<char>("p", opp, bgf::PlayerType::AI))) return -1000;
    auto scoreLine = [&](char a, char c, char d){
        int m=0,o=0,e=0; for(char ch:{a,c,d}){ if(ch==me)++m; else if(ch==opp)++o; else ++e; }
        if (m>0 && o>0) return 0;
        if (m==2 && e==1) return 10;
        if (m==1 && e==2) return 1;
        if (o==2 && e==1) return -12;
        if (o==1 && e==2) return -1;
        return 0;
    };
    int s=0;
    for(int i=0;i<3;++i){ s+=scoreLine(b.get_cell(i,0),b.get_cell(i,1),b.get_cell(i,2));
                          s+=scoreLine(b.get_cell(0,i),b.get_cell(1,i),b.get_cell(2,i)); }
    s+=scoreLine(b.get_cell(0,0),b.get_cell(1,1),b.get_cell(2,2));
    s+=scoreLine(b.get_cell(0,2),b.get_cell(1,1),b.get_cell(2,0));
    // center preference
    if (b.get_cell(1,1)==me) s+=3; else if (b.get_cell(1,1)==opp) s-=3;
    return s;
}

int InfinitySmartPlayer::minimax(InfinityBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    char me=this->symbol, opp=opponent_symbol();
    bgf::Player<char> meP("me", me, bgf::PlayerType::AI);
    bgf::Player<char> opP("op", opp, bgf::PlayerType::AI);
    if (b.is_win(meP)) return 1000 - depth;
    if (b.is_win(opP)) return depth - 1000;
    if (depth == 0) return evaluate(b);
    char sym = maximizing ? me : opp;
    auto moves = b.get_valid_moves(sym);
    if (moves.empty()) return evaluate(b);
    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (auto &m : moves) {
            b.update_board(m);
            best = std::max(best, minimax(b, depth-1, alpha, beta, false));
            b.undo_move(m);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (auto &m : moves) {
            b.update_board(m);
            best = std::min(best, minimax(b, depth-1, alpha, beta, true));
            b.undo_move(m);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> InfinitySmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<InfinityBoard*>(cloned.get());
    if (!sim) return std::nullopt;
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;
    // immediate win
    for (auto &m : moves) { sim->update_board(m); bool w=sim->is_win(bgf::Player<char>("p",this->symbol,bgf::PlayerType::AI)); sim->undo_move(m); if (w) return m; }
    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best = moves.front();
    for (auto &m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, MAX_DEPTH-1, std::numeric_limits<int>::min()/2, std::numeric_limits<int>::max()/2, false);
        sim->undo_move(m);
        if (score > bestScore) { bestScore = score; best = m; }
    }
    return best;
}
