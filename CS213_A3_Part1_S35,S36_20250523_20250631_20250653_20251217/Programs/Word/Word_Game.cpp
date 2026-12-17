#include "Word_Game.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

static std::string find_dict_path() {
    // try common locations relative to working dir
    const char* candidates[] = {
        "dic.txt",
        "Word/dic.txt",
        "Programs/Word/dic.txt",
        "../Programs/Word/dic.txt",
        "../../Programs/Word/dic.txt"
    };
    for (auto p : candidates) {
        std::ifstream f(p);
        if (f.good()) return p;
    }
    return "dic.txt";
}

void WordBoard::load_dictionary() {
    dict_.clear();
    std::ifstream in(find_dict_path());
    std::string w;
    while (in >> w) {
        // normalize
        std::string s;
        s.reserve(w.size());
        for (char c : w) if (std::isalpha((unsigned char)c)) s.push_back((char)std::toupper((unsigned char)c));
        if (s.size() == 3) dict_.insert(s);
    }
    // Fallback minimal list if file missing (should not happen in submission)
    if (dict_.empty()) {
        const char* basic[] = {"CAT","DOG","BAT","RAT","HAT","MAT","SAT","CAR","BAR","TAR","WIN","SUN","FUN","RUN","MAN","CAN","PAN","FAN"};
        for (auto s : basic) dict_.insert(s);
    }
}

bool WordBoard::is_letter(char c) { return std::isalpha((unsigned char)c) != 0; }
char WordBoard::to_upper_char(char c) { return (char)std::toupper((unsigned char)c); }

bool WordBoard::is_valid_word(const std::string& w) const {
    return dict_.find(w) != dict_.end();
}

std::string WordBoard::get_line3(int r0,int c0,int r1,int c1,int r2,int c2) const {
    std::string s;
    s.push_back(board[r0][c0]);
    s.push_back(board[r1][c1]);
    s.push_back(board[r2][c2]);
    return s;
}

bool WordBoard::forms_valid_word() const {
    static const int lines[8][6] = {
        {0,0,0,1,0,2}, {1,0,1,1,1,2}, {2,0,2,1,2,2},
        {0,0,1,0,2,0}, {0,1,1,1,2,1}, {0,2,1,2,2,2},
        {0,0,1,1,2,2}, {0,2,1,1,2,0}
    };
    for (auto &ln : lines) {
        std::string s = get_line3(ln[0],ln[1],ln[2],ln[3],ln[4],ln[5]);
        bool allLetters = true;
        for (char c : s) if (!is_letter(c) || c == BLANK) { allLetters = false; break; }
        if (allLetters && is_valid_word(s)) return true;
    }
    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x,y)) return false;
    if (board[x][y] != BLANK) return false;
    if (!is_letter(sym)) return false;
    board[x][y] = to_upper_char(sym);
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x,y)) return false;
    if (board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& /*player*/) const {
    // Any valid word on board means the player who just moved won.
    return forms_valid_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    // Draw if board full and no valid word formed.
    if (forms_valid_word()) return false;
    for (int r=0;r<3;++r) for(int c=0;c<3;++c) if (board[r][c]==BLANK) return false;
    return true;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char /*symbol*/) const {
    std::vector<bgf::Move<char>> moves;
    if (forms_valid_word()) return moves;
    // For random/AI fallback: generate moves for common letters only to keep it sane.
    static const std::string letters = "AEIOUBCDFGHJKLMNPRSTWY";
    for (int r=0;r<3;++r) {
        for (int c=0;c<3;++c) {
            if (board[r][c] != BLANK) continue;
            for (char ch : letters) moves.emplace_back(r,c,ch);
        }
    }
    return moves;
}

// ==================== Smart Player ====================

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char WordSmartPlayer::opponent_symbol() const { return (this->symbol=='X')?'O':'X'; }

int WordSmartPlayer::evaluate(const WordBoard& b) const {
    // Heuristic: count "almost words" - 2 letters form start of valid word and 3rd is blank
    static const int lines[8][6] = {
        {0,0,0,1,0,2},{1,0,1,1,1,2},{2,0,2,1,2,2},
        {0,0,1,0,2,0},{0,1,1,1,2,1},{0,2,1,2,2,2},
        {0,0,1,1,2,2},{0,2,1,1,2,0}
    };
    int score = 0;
    for (auto &ln : lines) {
        char a=b.get_cell(ln[0],ln[1]), c=b.get_cell(ln[2],ln[3]), d=b.get_cell(ln[4],ln[5]);
        int blanks = 0; int letters = 0;
        for(char ch:{a,c,d}) { if(ch==WordBoard::BLANK) ++blanks; else ++letters; }
        if (blanks == 1 && letters == 2) {
            // see if any letter can complete a valid word
            int completions = 0;
            for (char t='A'; t<='Z'; ++t) {
                std::string s;
                s.push_back(a==WordBoard::BLANK?t:a);
                s.push_back(c==WordBoard::BLANK?t:c);
                s.push_back(d==WordBoard::BLANK?t:d);
                if (b.is_valid_word(s)) ++completions;
            }
            // a line with completions is dangerous for whoever moves next? 
            // In word TT, the player who completes the word wins. So having a completable line is good if it's our turn.
            score += completions;
        }
    }
    return score;
}

int WordSmartPlayer::minimax(WordBoard& b, int depth, bool maximizing, int alpha, int beta) const {
    // Terminal: if a word exists, the player who just moved won.
    // But we evaluate from perspective of 'maximizing' player about to move? 
    // We call minimax after a move; if word formed, previous mover won.
    if (b.forms_valid_word()) {
        // the side that just moved created a word -> winner is opposite of 'maximizing' flag
        return maximizing ? -1000 + depth : 1000 - depth;
    }
    // draw/full
    bool full = true;
    for (int r=0;r<3&&full;++r) for(int c=0;c<3;++c) if (b.get_cell(r,c)==WordBoard::BLANK) full=false;
    if (full) return 0;
    if (depth == 0) return evaluate(b);

    // candidate moves: try placing letters that can complete a word first, else try a few vowels/consonants
    struct Cand { int priority; int r; int c; char ch; };
    std::vector<Cand> cands;
    static const std::string tryLetters = "AEIOURSTLNBCDFGHJKMPQVWXYZ";
    for (int r=0;r<3;++r) for (int c=0;c<3;++c) {
        if (b.get_cell(r,c) != WordBoard::BLANK) continue;
        for (char ch : tryLetters) {
            bgf::Move<char> m(r,c,ch);
            b.update_board(m);
            bool win = b.forms_valid_word();
            int prio = win ? 100 : 0;
            if (!win) {
                prio = 1;
            }
            b.undo_move(m);
            if (win) {
                cands.push_back(Cand{prio, r, c, ch});
            } else {
                // limit non-winning branching: only consider a subset of letters per cell
                if (prio > 0 && (ch=='A'||ch=='E'||ch=='I'||ch=='O'||ch=='U'||ch=='S'||ch=='T'||ch=='R'||ch=='N'||ch=='L')) {
                    cands.push_back(Cand{prio, r, c, ch});
                }
            }
        }
    }
    // if no candidates (shouldn't happen), fallback
    if (cands.empty()) {
        for (int r=0;r<3;++r) for(int c=0;c<3;++c) if (b.get_cell(r,c)==WordBoard::BLANK) {
            for (char ch : std::string("AEIOU")) cands.push_back(Cand{0, r, c, ch});
        }
    }
    // sort by priority desc
    std::sort(cands.begin(), cands.end(), [](auto &a, auto &b){ return a.priority > b.priority; });
    // cap branching
    if ((int)cands.size() > 18) cands.resize(18);

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (auto &cm : cands) {
            bgf::Move<char> mv(cm.r, cm.c, cm.ch);
            b.update_board(mv);
            int val = minimax(b, depth-1, false, alpha, beta);
            b.undo_move(mv);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (auto &cm : cands) {
            bgf::Move<char> mv(cm.r, cm.c, cm.ch);
            b.update_board(mv);
            int val = minimax(b, depth-1, true, alpha, beta);
            b.undo_move(mv);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto cloned = board->clone();
    auto* sim = dynamic_cast<WordBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    // 1. immediate winning move: any cell+letter that forms a valid word
    static const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (int r=0;r<3;++r) for(int c=0;c<3;++c) {
        if (sim->get_cell(r,c) != WordBoard::BLANK) continue;
        for (char ch : letters) {
            bgf::Move<char> m(r,c,ch);
            sim->update_board(m);
            bool win = sim->forms_valid_word();
            sim->undo_move(m);
            if (win) return m;
        }
    }

    // 2. minimax over reasonable candidate set
    struct Cand { int score; bgf::Move<char> move; };
    std::vector<Cand> cands;
    for (int r=0;r<3;++r) for(int c=0;c<3;++c) {
        if (sim->get_cell(r,c) != WordBoard::BLANK) continue;
        // try letters that participate in possible dictionary words for this line
        // cheap approach: try common letters
        for (char ch : std::string("AEIOURSTLNBCD")) {
            bgf::Move<char> m(r,c,ch);
            sim->update_board(m);
            int sc = minimax(*sim, MAX_DEPTH-1, false, std::numeric_limits<int>::min()/2, std::numeric_limits<int>::max()/2);
            sim->undo_move(m);
            cands.push_back({sc, m});
        }
    }
    if (cands.empty()) {
        // fallback: any empty cell, letter A
        for (int r=0;r<3;++r) for(int c=0;c<3;++c) if (sim->get_cell(r,c)==WordBoard::BLANK) return bgf::Move<char>(r,c,'A');
        return std::nullopt;
    }
    auto best = std::max_element(cands.begin(), cands.end(), [](auto&a,auto&b){return a.score<b.score;});
    // avoid moves that give opponent immediate win if possible: check opponent replies
    // simple safety filter
    std::sort(cands.begin(), cands.end(), [](auto&a,auto&b){return a.score>b.score;});
    for (auto &cand : cands) {
        sim->update_board(cand.move);
        // does opponent have immediate win?
        bool oppWins = false;
        for (int r=0;r<3 && !oppWins;++r) for(int c=0;c<3 && !oppWins;++c) {
            if (sim->get_cell(r,c) != WordBoard::BLANK) continue;
            for (char ch : letters) {
                bgf::Move<char> om(r,c,ch);
                sim->update_board(om);
                bool w = sim->forms_valid_word();
                sim->undo_move(om);
                if (w) { oppWins = true; break; }
            }
        }
        sim->undo_move(cand.move);
        if (!oppWins) return cand.move;
    }
    return best->move;
}

// ==================== Console UI ====================

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:     return std::make_shared<WordSmartPlayer>(name, symbol);
        default:                      return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create("Player 1", '1'), create("Player 2", '2') };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    char letter;
    std::cout << "\n" << player.get_name() << " enter row col letter (e.g. 0 1 A): ";
    if (!(std::cin >> r >> c >> letter)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    if (r < 0 || r > 2 || c < 0 || c > 2) return std::nullopt;
    if (!WordBoard::is_letter(letter)) return std::nullopt;
    return bgf::Move<char>(r, c, WordBoard::to_upper_char(letter));
}
