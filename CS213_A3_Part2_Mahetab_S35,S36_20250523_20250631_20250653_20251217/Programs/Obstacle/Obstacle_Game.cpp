/**
 * @file Obstacle_Game.cpp
 * @brief Implementation of Obstacle Tic-Tac-Toe (6x6, 4-in-a-row, 2 obstacles per round).
 */

#include "Obstacle_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

ObstacleBoard::ObstacleBoard(unsigned int seed)
    : bgf::Board<char>(6, 6, BLANK), rng(seed) {}

void ObstacleBoard::add_random_obstacles(int count) {
    std::vector<std::pair<int, int>> empties;
    empties.reserve(static_cast<size_t>(rows * columns));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                empties.emplace_back(r, c);
            }
        }
    }

    std::shuffle(empties.begin(), empties.end(), rng);
    int to_place = std::min(count, static_cast<int>(empties.size()));
    for (int i = 0; i < to_place; ++i) {
        board[empties[i].first][empties[i].second] = OBSTACLE;
    }
}

bool ObstacleBoard::update_board(const bgf::Move<char>& move) {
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
    ++n_moves;
    ++round_moves;

    // After every round (one move by each player), add two random obstacles,
    // but only if the round-completing move did not already end the game.
    if (round_moves == 2) {
        round_moves = 0;
        if (!has_four_in_row(sym) && !has_four_in_row((sym == 'X') ? 'O' : 'X')) {
            add_random_obstacles(2);
        }
    }

    return true;
}

bool ObstacleBoard::has_four_in_row(char sym) const {
    static const int dr[4] = {0, 1, 1, 1};
    static const int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != sym) continue;
            for (int d = 0; d < 4; ++d) {
                bool ok = true;
                for (int k = 1; k < WIN_LENGTH; ++k) {
                    int nr = r + dr[d] * k;
                    int nc = c + dc[d] * k;
                    if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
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

bool ObstacleBoard::is_win(const bgf::Player<char>& player) const {
    return has_four_in_row(player.get_symbol());
}

bool ObstacleBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    if (has_four_in_row('X') || has_four_in_row('O')) {
        return false;
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                return false;
            }
        }
    }
    return true;
}

std::vector<bgf::Move<char>> ObstacleBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (has_four_in_row('X') || has_four_in_row('O')) {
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

std::unique_ptr<bgf::Board<char>> ObstacleBoard::clone() const {
    return std::make_unique<ObstacleBoard>(*this);
}

// ==================== ObstacleConsoleUI ====================

ObstacleConsoleUI::ObstacleConsoleUI() : bgf::ConsoleUI<char>(3) {}

bgf::PlayerType ObstacleConsoleUI::prompt_obstacle_player_type(const std::string& label) {
    std::cout << "Choose " << label << " type:\n"
              << "1. Human\n"
              << "2. Random Computer\n> ";
    int choice = 1;
    while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
        if (std::cin.eof()) {
            return bgf::PlayerType::HUMAN;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }
    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

void ObstacleConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n  Obstacles Tic-Tac-Toe  (# = obstacle, 4-in-a-row wins)\n";
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstacleConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<ObstacleSmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// ==================== ObstacleSmartPlayer ====================

ObstacleSmartPlayer::ObstacleSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char ObstacleSmartPlayer::opponent_symbol() const { return (this->symbol == 'X') ? 'O' : 'X'; }

int ObstacleSmartPlayer::evaluate(const ObstacleBoard& b) const {
    char me = this->symbol; char opp = opponent_symbol();
    if (b.has_four_in_row(me)) return 100000;
    if (b.has_four_in_row(opp)) return -100000;
    auto scoreWindow = [&](char a, char c, char d, char e){
        int m=0,o=0,bl=0;
        for(char ch:{a,c,d,e}){ if(ch==me)++m; else if(ch==opp)++o; else if(ch==ObstacleBoard::BLANK)++bl; }
        if (m>0 && o>0) return 0;
        if (m==4) return 10000;
        if (o==4) return -10000;
        if (m==3 && bl==1) return 50;
        if (m==2 && bl==2) return 10;
        if (m==1 && bl==3) return 1;
        if (o==3 && bl==1) return -60;
        if (o==2 && bl==2) return -10;
        if (o==1 && bl==3) return -1;
        return 0;
    };
    int score=0;
    const int R=b.get_rows(), C=b.get_columns();
    for(int r=0;r<R;++r) for(int c=0;c<=C-4;++c) score += scoreWindow(b.get_cell(r,c),b.get_cell(r,c+1),b.get_cell(r,c+2),b.get_cell(r,c+3));
    for(int c=0;c<C;++c) for(int r=0;r<=R-4;++r) score += scoreWindow(b.get_cell(r,c),b.get_cell(r+1,c),b.get_cell(r+2,c),b.get_cell(r+3,c));
    for(int r=0;r<=R-4;++r) for(int c=0;c<=C-4;++c) score += scoreWindow(b.get_cell(r,c),b.get_cell(r+1,c+1),b.get_cell(r+2,c+2),b.get_cell(r+3,c+3));
    for(int r=0;r<=R-4;++r) for(int c=3;c<C;++c) score += scoreWindow(b.get_cell(r,c),b.get_cell(r+1,c-1),b.get_cell(r+2,c-2),b.get_cell(r+3,c-3));
    // center preference
    for(int r=1;r<=4;++r) for(int c=1;c<=4;++c){ if(b.get_cell(r,c)==me) score+=2; else if(b.get_cell(r,c)==opp) score-=2; }
    return score;
}

int ObstacleSmartPlayer::minimax(ObstacleBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    char me=this->symbol, opp=opponent_symbol();
    if (b.has_four_in_row(me)) return 100000 + depth;
    if (b.has_four_in_row(opp)) return -100000 - depth;
    // draw?
    bool any=false; for(int r=0;r<b.get_rows()&&!any;++r) for(int c=0;c<b.get_columns();++c) if(b.get_cell(r,c)==ObstacleBoard::BLANK) {any=true;break;}
    if (!any) return 0;
    if (depth==0) return evaluate(b);

    char sym = maximizing ? me : opp;
    auto moves = b.get_valid_moves(sym);
    if (moves.empty()) return evaluate(b);

    // order moves by center proximity
    std::sort(moves.begin(), moves.end(), [](auto &a, auto &b){
        auto sc=[](const bgf::Move<char>& m){ int dr=m.get_x()-2, dc=m.get_y()-2; return dr*dr+dc*dc; };
        return sc(a)<sc(b);
    });

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (auto &m : moves) {
            // simulate: place symbol directly (bypass obstacle addition randomness for search stability)
            // We use a manual apply/undo on the board matrix via a clone-like approach.
            // Easiest: clone then apply move but clone preserves rng; obstacle addition will happen.
            // To keep search deterministic, we apply manually.
            // Manual apply:
            ObstacleBoard sim = b; // copy
            // apply move without triggering extra obstacles by calling update_board on copy?
            // update_board WILL add obstacles after round of 2 moves. That makes minimax stochastic.
            // We accept this as a heuristic (shallow depth). For better determinism, do raw placement.
            // Raw placement:
            // (can't access private board vector directly) so use update_board; stochasticity is limited.
            sim.update_board(m);
            int val = minimax(sim, depth-1, alpha, beta, false);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (auto &m : moves) {
            ObstacleBoard sim = b;
            sim.update_board(m);
            int val = minimax(sim, depth-1, alpha, beta, true);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> ObstacleSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<ObstacleBoard*>(cloned.get());
    if (!sim) return std::nullopt;
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    // immediate win
    for (auto &m : moves) {
        ObstacleBoard tmp = *sim;
        // manual check by placing on temp via update_board (may add obstacles but win is checked before adding)
        // Actually update_board adds obstacles only if round completes and no win.
        // Simpler: place directly by copying board state through clone+manual? can't. use update_board.
        tmp.update_board(m);
        if (tmp.has_four_in_row(this->symbol)) return m;
    }
    // block opponent immediate win
    char opp = opponent_symbol();
    auto oppMoves = sim->get_valid_moves(opp);
    // (we'll just use minimax which will see it)

    int bestScore = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best = moves.front();
    int alpha = std::numeric_limits<int>::min()/2;
    int beta  = std::numeric_limits<int>::max()/2;
    for (auto &m : moves) {
        ObstacleBoard tmp = *sim;
        tmp.update_board(m);
        int score = minimax(tmp, MAX_DEPTH-1, alpha, beta, false);
        if (score > bestScore) { bestScore = score; best = m; }
        alpha = std::max(alpha, bestScore);
    }
    return best;
}


std::optional<bgf::Move<char>> ObstacleConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1;
    int y = -1;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (x) and col (y) [0 to 5]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 5 || y < 0 || y > 5) {
        if (std::cin.eof()) {
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers between 0 and 5: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
