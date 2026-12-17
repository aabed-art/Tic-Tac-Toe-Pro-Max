#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include "BoardGame_Framework.h"
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "FourByFour_Game.h"
#include "FiveByFive_Game.h"
#include "Infinity_Game.h"
#include "Misere_Game.h"
#include "Obstacle_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "Ultimate_Game.h"
#include "Word_Game.h"

namespace {

enum class GameId {
    None,
    Ultimate,
    Obstacles,
    Infinity,
    SUS,
    FourInARow,
    Misere,
    Diamond,
    FourByFour,
    FiveByFive,
    Pyramid,
    Word
};

struct GameInfo {
    GameId id;
    const char* name;
    const char* category;
};

const GameInfo kGames[] = {
    {GameId::Ultimate,   "Ultimate Tic-Tac-Toe",        "Group"},
    {GameId::Obstacles,  "Obstacles Tic-Tac-Toe (6x6)", "Group"},
    {GameId::Infinity,   "Infinity Tic-Tac-Toe (3x3)",  "Group"},
    {GameId::SUS,        "SUS (3x3)",                   "Individual"},
    {GameId::FourInARow, "Four-in-a-Row (6x7)",         "Individual"},
    {GameId::Misere,     "Misere Tic-Tac-Toe (3x3)",    "Individual"},
    {GameId::Diamond,    "Diamond Tic-Tac-Toe",         "Individual"},
    {GameId::FourByFour, "4x4 Tic-Tac-Toe (Moving)",    "Individual"},
    {GameId::FiveByFive, "5x5 Tic-Tac-Toe (Most 3s)",   "Individual"},
    {GameId::Pyramid,    "Pyramid Tic-Tac-Toe",         "Individual"},
    {GameId::Word,       "Word Tic-Tac-Toe",            "Individual"},
};

enum class PlayerKind { Human = 0, Random = 1, Smart = 2 };

const char* kindName(PlayerKind k) {
    switch (k) { case PlayerKind::Human: return "Human"; case PlayerKind::Random: return "Random Computer"; case PlayerKind::Smart: return "Smart AI"; }
    return "Human";
}

struct Session {
    GameId id = GameId::None;
    std::string title;
    std::shared_ptr<bgf::Board<char>> board;
    std::array<std::shared_ptr<bgf::Player<char>>,2> players;
    std::unique_ptr<bgf::GameEngine<char>> engine;
    // UI interaction state
    bool awaitingOrigin = false; // for 4x4 moving
    int selR = -1, selC = -1;
    char wordLetter = 'A';
    std::string status;
    std::string lastError;

    const bgf::Player<char>& current() const { return engine->get_current_player(); }
    bool isHumanTurn() const { return engine->get_status() == bgf::GameStatus::IN_PROGRESS && current().get_type() == bgf::PlayerType::HUMAN; }
    bool isAITurn() const { return engine->get_status() == bgf::GameStatus::IN_PROGRESS && current().get_type() != bgf::PlayerType::HUMAN; }
};

static std::shared_ptr<bgf::Player<char>> makePlayer(GameId id, PlayerKind kind, std::string name, char symbol) {
    if (kind == PlayerKind::Random) return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (kind == PlayerKind::Smart) {
        switch (id) {
        case GameId::Ultimate:   return std::make_shared<UltimateSmartPlayer>(name, symbol);
        case GameId::Obstacles:  return std::make_shared<ObstacleSmartPlayer>(name, symbol);
        case GameId::Infinity:   return std::make_shared<InfinitySmartPlayer>(name, symbol);
        case GameId::SUS:        return std::make_shared<SUSSmartPlayer>(name, symbol);
        case GameId::FourInARow: return std::make_shared<FourInARowSmartPlayer>(name, symbol);
        case GameId::Misere:     return std::make_shared<MisereSmartPlayer>(name, symbol);
        case GameId::Diamond:    return std::make_shared<DiamondSmartPlayer>(name, symbol);
        case GameId::FourByFour: return std::make_shared<FourByFourSmartPlayer>(name, symbol);
        case GameId::FiveByFive: return std::make_shared<FiveByFiveSmartPlayer>(name, symbol);
        case GameId::Pyramid:    return std::make_shared<PyramidSmartPlayer>(name, symbol);
        case GameId::Word:       return std::make_shared<WordSmartPlayer>(name, symbol);
        default: break;
        }
    }
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

static std::unique_ptr<Session> createSession(GameId id, PlayerKind pk1, PlayerKind pk2) {
    auto s = std::make_unique<Session>();
    s->id = id;
    switch (id) {
    case GameId::Ultimate:   s->board = std::make_shared<UltimateBoard>(); s->title = "Ultimate Tic-Tac-Toe"; break;
    case GameId::Obstacles:  s->board = std::make_shared<ObstacleBoard>(); s->title = "Obstacles Tic-Tac-Toe"; break;
    case GameId::Infinity:   s->board = std::make_shared<InfinityBoard>(); s->title = "Infinity Tic-Tac-Toe"; break;
    case GameId::SUS:        s->board = std::make_shared<SUSBoard>(); s->title = "SUS"; break;
    case GameId::FourInARow: s->board = std::make_shared<FourInARowBoard>(); s->title = "Four-in-a-Row"; break;
    case GameId::Misere:     s->board = std::make_shared<MisereBoard>(); s->title = "Misere Tic-Tac-Toe"; break;
    case GameId::Diamond:    s->board = std::make_shared<DiamondBoard>(); s->title = "Diamond Tic-Tac-Toe"; break;
    case GameId::FourByFour: s->board = std::make_shared<FourByFourBoard>(); s->title = "4x4 Tic-Tac-Toe"; break;
    case GameId::FiveByFive: s->board = std::make_shared<FiveByFiveBoard>(); s->title = "5x5 Tic-Tac-Toe"; break;
    case GameId::Pyramid:    s->board = std::make_shared<PyramidBoard>(); s->title = "Pyramid Tic-Tac-Toe"; break;
    case GameId::Word:       s->board = std::make_shared<WordBoard>(); s->title = "Word Tic-Tac-Toe"; break;
    default: return nullptr;
    }
    s->players[0] = makePlayer(id, pk1, "Player 1", 'X');
    s->players[1] = makePlayer(id, pk2, "Player 2", 'O');
    s->engine = std::make_unique<bgf::GameEngine<char>>(s->board, s->players, nullptr);
    s->status = "Game started. " + s->engine->get_current_player().get_name() + "'s turn.";
    return s;
}

static ImVec4 cellColor(char c, bool validTarget, bool selected) {
    if (selected) return ImVec4(0.35f, 0.55f, 0.95f, 1.0f);
    if (c == 'X') return ImVec4(0.80f, 0.25f, 0.25f, 1.0f);
    if (c == 'O') return ImVec4(0.20f, 0.55f, 0.90f, 1.0f);
    if (c == '#' ) return ImVec4(0.20f, 0.20f, 0.20f, 1.0f);
    if (c == 'S') return ImVec4(0.20f, 0.70f, 0.40f, 1.0f);
    if (c == 'U') return ImVec4(0.85f, 0.55f, 0.15f, 1.0f);
    if (validTarget) return ImVec4(0.20f, 0.35f, 0.20f, 1.0f);
    return ImVec4(0.18f, 0.18f, 0.18f, 1.0f);
}

static void pushCellStyle(char c, bool validTarget, bool selected) {
    ImVec4 col = cellColor(c, validTarget, selected);
    ImGui::PushStyleColor(ImGuiCol_Button, col);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(col.x + 0.1f, col.y + 0.1f, col.z + 0.1f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(col.x + 0.2f, col.y + 0.2f, col.z + 0.2f, 1.0f));
}

static std::string cellLabel(char c) {
    if (c == ' ' || c == '.') return " ";
    if (c == '#') return "#";
    return std::string(1, c);
}

static void tryApplyMove(Session& s, const bgf::Move<char>& move) {
    if (!s.engine || s.engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    if (!s.isHumanTurn()) return;
    if (s.engine->submit_move(move)) {
        s.lastError.clear();
        if (s.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            s.status = s.engine->get_current_player().get_name() + " (" + std::string(1, s.engine->get_current_player().get_symbol()) + ") turn.";
        } else {
            s.status = s.engine->get_status_message();
        }
    } else {
        s.lastError = "Invalid move.";
    }
}

static void renderStatus(Session& s) {
    ImGui::Separator();
    ImGui::TextWrapped("Status: %s", s.status.c_str());
    if (!s.lastError.empty()) ImGui::TextColored(ImVec4(1,0.4f,0.4f,1), "%s", s.lastError.c_str());
    if (s.engine) {
        auto st = s.engine->get_status();
        if (st == bgf::GameStatus::WIN) ImGui::TextColored(ImVec4(0.3f,1,0.4f,1), "Result: %s", s.engine->get_status_message().c_str());
        else if (st == bgf::GameStatus::LOSE) ImGui::TextColored(ImVec4(1,0.5f,0.2f,1), "Result: %s", s.engine->get_status_message().c_str());
        else if (st == bgf::GameStatus::DRAW) ImGui::TextColored(ImVec4(1,1,0.4f,1), "Result: %s", s.engine->get_status_message().c_str());
        else ImGui::Text("Current: %s (%c)", s.engine->get_current_player().get_name().c_str(), s.engine->get_current_player().get_symbol());
    }
}

static void renderGrid(Session& s, int rows, int cols, float cellSize = 48.0f) {
    auto mat = s.board->get_display_matrix();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (c > 0) ImGui::SameLine();
            char ch = mat[r][c];
            bool selected = (s.awaitingOrigin && s.selR == r && s.selC == c);
            bool validTarget = false;
            // highlight legal targets for 4x4 move selection
            if (s.id == GameId::FourByFour && s.awaitingOrigin && s.isHumanTurn()) {
                int dr = std::abs(r - s.selR) + std::abs(c - s.selC);
                if (dr == 1 && ch == FourByFourBoard::BLANK) validTarget = true;
            }
            pushCellStyle(ch, validTarget, selected);
            std::string label = cellLabel(ch);
            std::string id = label + "##" + std::to_string(r) + "_" + std::to_string(c);
            if (ImGui::Button(id.c_str(), ImVec2(cellSize, cellSize))) {
                if (s.isHumanTurn()) {
                    if (s.id == GameId::FourByFour) {
                        char me = s.current().get_symbol();
                        if (!s.awaitingOrigin) {
                            if (ch == me) { s.awaitingOrigin = true; s.selR = r; s.selC = c; s.lastError.clear(); }
                            else { s.lastError = "Select one of your tokens first."; }
                        } else {
                            if (r == s.selR && c == s.selC) { s.awaitingOrigin = false; s.selR=s.selC=-1; }
                            else {
                                bgf::Move<char> mv(r, c, me, s.selR, s.selC);
                                s.awaitingOrigin = false;
                                int orr=s.selR, occ=s.selC; s.selR=s.selC=-1;
                                (void)orr; (void)occ;
                                tryApplyMove(s, mv);
                            }
                        }
                    } else if (s.id == GameId::Word) {
                        tryApplyMove(s, bgf::Move<char>(r, c, WordBoard::to_upper_char(s.wordLetter)));
                    } else {
                        tryApplyMove(s, bgf::Move<char>(r, c, s.current().get_symbol()));
                    }
                }
            }
            ImGui::PopStyleColor(3);
        }
    }
}

static void renderFourInARow(Session& s) {
    // column buttons
    for (int c = 0; c < 7; ++c) {
        if (c>0) ImGui::SameLine();
        std::string lbl = std::to_string(c) + "##col" + std::to_string(c);
        if (ImGui::Button(lbl.c_str(), ImVec2(48, 28))) {
            if (s.isHumanTurn()) {
                auto* b = dynamic_cast<FourInARowBoard*>(s.board.get());
                int row = b ? b->get_lowest_empty_row(c) : -1;
                tryApplyMove(s, bgf::Move<char>(row, c, s.current().get_symbol()));
            }
        }
    }
    renderGrid(s, 6, 7, 48.0f);
}

static void renderPyramid(Session& s) {
    auto mat = s.board->get_display_matrix();
    auto drawCell = [&](int r, int c) {
        bool valid = PyramidBoard::is_valid_cell(r,c);
        char ch = mat[r][c];
        if (!valid) {
            ImGui::Dummy(ImVec2(48,48));
        } else {
            pushCellStyle(ch, false, false);
            std::string label = cellLabel(ch);
            std::string id = label + "##p" + std::to_string(r) + "_" + std::to_string(c);
            if (ImGui::Button(id.c_str(), ImVec2(48,48))) {
                if (s.isHumanTurn()) tryApplyMove(s, bgf::Move<char>(r,c,s.current().get_symbol()));
            }
            ImGui::PopStyleColor(3);
        }
    };
    // row 0 centered
    ImGui::Dummy(ImVec2(104, 0)); ImGui::SameLine(); drawCell(0,2);
    ImGui::Dummy(ImVec2(52,0)); ImGui::SameLine(); drawCell(1,1); ImGui::SameLine(); drawCell(1,2); ImGui::SameLine(); drawCell(1,3);
    drawCell(2,0); ImGui::SameLine(); drawCell(2,1); ImGui::SameLine(); drawCell(2,2); ImGui::SameLine(); drawCell(2,3); ImGui::SameLine(); drawCell(2,4);
}

static void renderDiamond(Session& s) {
    auto mat = s.board->get_display_matrix();
    for (int r=0;r<7;++r) {
        // indent
        int validCount = 0;
        for(int c=0;c<7;++c) if (DiamondBoard::is_diamond_cell(r,c)) validCount++;
        int indent = (7 - validCount) * 26;
        if (indent>0) { ImGui::Dummy(ImVec2((float)indent,0)); ImGui::SameLine(); }
        bool first=true;
        for(int c=0;c<7;++c) {
            if (!DiamondBoard::is_diamond_cell(r,c)) continue;
            if (!first) ImGui::SameLine();
            first=false;
            char ch = mat[r][c];
            pushCellStyle(ch,false,false);
            std::string label = cellLabel(ch);
            std::string id = label + "##d" + std::to_string(r) + "_" + std::to_string(c);
            if (ImGui::Button(id.c_str(), ImVec2(48,48))) {
                if (s.isHumanTurn()) tryApplyMove(s, bgf::Move<char>(r,c,s.current().get_symbol()));
            }
            ImGui::PopStyleColor(3);
        }
    }
}

static void renderUltimate(Session& s) {
    auto* b = dynamic_cast<UltimateBoard*>(s.board.get());
    auto mat = s.board->get_display_matrix();
    auto forced = b ? b->get_forced_sub_board() : std::nullopt;
    ImGui::Text("Meta board (big):");
    if (b) {
        const auto& mb = b->get_main_board();
        for (int br=0;br<3;++br) {
            for (int bc=0;bc<3;++bc) {
                if (bc>0) ImGui::SameLine();
                char st = mb[br][bc];
                std::string lab = std::string(1, st==' ' ? '.' : st) + "##mb" + std::to_string(br) + std::to_string(bc);
                bool isForced = forced && forced->first==br && forced->second==bc;
                pushCellStyle(st, isForced, false);
                ImGui::Button(lab.c_str(), ImVec2(28,28));
                ImGui::PopStyleColor(3);
            }
        }
        if (forced) ImGui::Text("Forced sub-board: (%d,%d)", forced->first, forced->second);
        else ImGui::Text("Free move (any open sub-board)");
    }
    ImGui::Separator();
    // 9x9 grid with spacing
    for (int r=0;r<9;++r) {
        for (int c=0;c<9;++c) {
            if (c>0) ImGui::SameLine();
            if (c==3 || c==6) { ImGui::Dummy(ImVec2(6,0)); ImGui::SameLine(); }
            char ch = mat[r][c];
            bool inForced = true;
            if (forced) inForced = (r/3==forced->first && c/3==forced->second);
            pushCellStyle(ch, inForced && ch==' ', false);
            std::string id = cellLabel(ch) + "##u" + std::to_string(r) + "_" + std::to_string(c);
            if (ImGui::Button(id.c_str(), ImVec2(34,34))) {
                if (s.isHumanTurn()) tryApplyMove(s, bgf::Move<char>(r,c,s.current().get_symbol()));
            }
            ImGui::PopStyleColor(3);
        }
        if (r==2 || r==5) { ImGui::Dummy(ImVec2(0,4)); }
    }
}

static void renderSUS(Session& s) {
    auto* b = dynamic_cast<SUSBoard*>(s.board.get());
    if (b) {
        ImGui::Text("Score S: %d    Score U: %d", b->get_score_s(), b->get_score_u());
    }
    ImGui::Text("Place your assigned letter on an empty cell.");
    renderGrid(s, 3, 3, 64.0f);
}

static void renderWord(Session& s) {
    ImGui::Text("Pick a letter, then click an empty cell to place it.");
    static char buf[2] = { 'A', 0 };
    buf[0] = s.wordLetter;
    ImGui::SetNextItemWidth(60);
    if (ImGui::InputText("Letter", buf, 2)) {
        if (std::isalpha((unsigned char)buf[0])) s.wordLetter = (char)std::toupper((unsigned char)buf[0]);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(A-Z)");
    renderGrid(s, 3, 3, 64.0f);
}

static void renderSession(Session& s) {
    ImGui::Text("%s", s.title.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton("Back to Menu##back")) { s.id = GameId::None; }
    ImGui::Separator();

    switch (s.id) {
    case GameId::FourInARow: renderFourInARow(s); break;
    case GameId::Pyramid:    renderPyramid(s); break;
    case GameId::Diamond:    renderDiamond(s); break;
    case GameId::Ultimate:   renderUltimate(s); break;
    case GameId::SUS:        renderSUS(s); break;
    case GameId::Word:       renderWord(s); break;
    case GameId::FourByFour:
        ImGui::Text("Click your token, then click an adjacent empty cell.");
        renderGrid(s, 4, 4, 56.0f);
        break;
    case GameId::FiveByFive:
        ImGui::Text("Place marks. Game ends after 24 moves (1 empty left). Most 3-in-a-rows wins.");
        renderGrid(s, 5, 5, 52.0f);
        break;
    case GameId::Obstacles:
        ImGui::Text("6x6, 4-in-a-row wins. '#' are obstacles (added after each round).");
        renderGrid(s, 6, 6, 44.0f);
        break;
    case GameId::Infinity:
        ImGui::Text("After 3 marks each (6 total), oldest mark vanishes on each new move.");
        renderGrid(s, 3, 3, 64.0f);
        break;
    case GameId::Misere:
        ImGui::Text("Misere: if you make 3-in-a-row, you LOSE.");
        renderGrid(s, 3, 3, 64.0f);
        break;
    default: ImGui::Text("Unknown game."); break;
    }

    // AI step
    if (s.isAITurn()) {
        // step one AI move per frame
        s.engine->step_ai();
        if (s.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
            s.status = s.engine->get_current_player().get_name() + " (" + std::string(1, s.engine->get_current_player().get_symbol()) + ") turn.";
        } else {
            s.status = s.engine->get_status_message();
        }
    }

    renderStatus(s);

    if (ImGui::Button("Restart")) {
        // recreate
        // handled by caller via flag; easier: set a marker
    }
}

} // namespace

int main(int, char**) {
    if (!glfwInit()) return 1;
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "FCAI Board Games - ImGui", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    std::unique_ptr<Session> session;
    int selectedGame = 0;
    int p1Kind = 0;
    int p2Kind = 2; // default smart for fun

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(1200, 760), ImGuiCond_FirstUseEver);
        ImGui::Begin("FCAI Board Games Suite (CS213 A3)");

        if (!session || session->id == GameId::None) {
            ImGui::TextWrapped("Select a game, choose player types, then click Start. All games use the same framework (no GUI code inside game logic).");
            ImGui::Separator();
            ImGui::Text("Games:");
            ImGui::BeginChild("games", ImVec2(420, 400), true);
            for (int i = 0; i < (int)(sizeof(kGames)/sizeof(kGames[0])); ++i) {
                std::string label = std::string(kGames[i].category) + ": " + kGames[i].name;
                if (ImGui::Selectable(label.c_str(), selectedGame == i)) selectedGame = i;
            }
            ImGui::EndChild();

            ImGui::SameLine();
            ImGui::BeginGroup();
            ImGui::Text("Setup");
            ImGui::Separator();
            ImGui::Text("Selected: %s", kGames[selectedGame].name);
            ImGui::Combo("Player 1 (X)", &p1Kind, "Human\0Random Computer\0Smart AI\0");
            ImGui::Combo("Player 2 (O)", &p2Kind, "Human\0Random Computer\0Smart AI\0");
            if (ImGui::Button("Start Game", ImVec2(160, 36))) {
                session = createSession(kGames[selectedGame].id, (PlayerKind)p1Kind, (PlayerKind)p2Kind);
            }
            ImGui::Spacing();
            ImGui::TextWrapped("Notes: Smart AI uses minimax/backtracking (depth-limited where needed). Obstacles/Infinity/Ultimate AIs evaluate on cloned states.");
            ImGui::EndGroup();
        } else {
            // running session
            if (ImGui::Button("Restart")) {
                session = createSession(session->id, (PlayerKind)p1Kind, (PlayerKind)p2Kind);
            }
            ImGui::SameLine();
            if (ImGui::Button("Main Menu")) {
                session.reset();
            }
            ImGui::Separator();
            if (session) renderSession(*session);
        }

        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.10f, 0.10f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
