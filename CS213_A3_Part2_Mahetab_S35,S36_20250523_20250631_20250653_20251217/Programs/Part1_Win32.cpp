#define NOMINMAX
#include <windows.h>

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "Obstacle_Game.h"
#include "Ultimate_Game.h"

namespace {

HWND g_status = nullptr;
HWND g_modeBtn = nullptr;
std::vector<HWND> g_cells;
HFONT g_font = nullptr;

std::unique_ptr<bgf::GameEngine<char>> g_game;
std::shared_ptr<UltimateBoard> g_ultimateBoard;

int g_rows = 0;
int g_cols = 0;
bool g_vsRandom = true;
int g_currentGame = 0; // 1 = Ultimate, 2 = Obstacles

void DestroyGrid() {
    for (HWND h : g_cells) {
        if (h) DestroyWindow(h);
    }
    g_cells.clear();
}

std::string CurrentStatusText() {
    if (!g_game) return "Choose a game.";
    if (g_game->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return g_game->get_status_message();
    }

    std::string text = "Turn: " + g_game->get_current_player().get_name() +
                       " (" + std::string(1, g_game->get_current_player().get_symbol()) + ")";

    if (g_currentGame == 1 && g_ultimateBoard) {
        auto forced = g_ultimateBoard->get_forced_sub_board();
        if (forced.has_value()) {
            text += " | Active board: (" + std::to_string(forced->first) + "," +
                    std::to_string(forced->second) + ")";
        } else {
            text += " | Active board: ANY";
        }
    }
    return text;
}

void SetStatus() {
    if (g_status) SetWindowTextA(g_status, CurrentStatusText().c_str());
}

void LayoutGrid(HWND hwnd) {
    DestroyGrid();
    if (g_rows <= 0 || g_cols <= 0) return;

    const int cell = (g_currentGame == 1) ? 42 : 60;
    const int left = 20;
    const int top = 100;

    g_cells.reserve(static_cast<size_t>(g_rows * g_cols));
    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            int id = 100 + r * g_cols + c;
            HWND btn = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                     left + c * cell, top + r * cell, cell - 2, cell - 2,
                                     hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                     nullptr, nullptr);
            SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
            g_cells.push_back(btn);
        }
    }
}

void UpdateScreen(HWND hwnd) {
    if (!g_game) return;

    const auto matrix = g_game->get_board().get_display_matrix();
    const bool over = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            const int idx = r * g_cols + c;
            if (idx >= static_cast<int>(g_cells.size())) continue;

            const char ch = matrix[r][c];
            char label[2] = {ch == ' ' ? ' ' : ch, '\0'};
            SetWindowTextA(g_cells[idx], label);

            bool enable = !over && ch == ' ';
            if (g_currentGame == 1 && g_ultimateBoard) {
                const int br = r / 3;
                const int bc = c / 3;
                const auto forced = g_ultimateBoard->get_forced_sub_board();
                const bool boardOk = !g_ultimateBoard->is_sub_board_closed(br, bc);
                const bool forcedOk = !forced.has_value() || (forced->first == br && forced->second == bc);
                enable = !over && ch == ' ' && boardOk && forcedOk;
            }

            EnableWindow(g_cells[idx], enable ? TRUE : FALSE);
        }
    }

    SetStatus();
    if (over) {
        MessageBoxA(hwnd, g_game->get_status_message().c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MakePlayers() {
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;
    if (g_vsRandom) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Random O", 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
    }
    return {p1, p2};
}

void ResizeForGame(HWND hwnd) {
    if (g_currentGame == 1) {
        SetWindowPos(hwnd, nullptr, 0, 0, 430, 560, SWP_NOMOVE | SWP_NOZORDER);
    } else {
        SetWindowPos(hwnd, nullptr, 0, 0, 420, 520, SWP_NOMOVE | SWP_NOZORDER);
    }
}

void StartUltimate(HWND hwnd) {
    g_currentGame = 1;
    g_ultimateBoard = std::make_shared<UltimateBoard>();
    auto players = MakePlayers();
    g_game = std::make_unique<bgf::GameEngine<char>>(g_ultimateBoard, players, nullptr);
    g_rows = 9;
    g_cols = 9;
    LayoutGrid(hwnd);
    ResizeForGame(hwnd);
    UpdateScreen(hwnd);
}

void StartObstacle(HWND hwnd) {
    g_currentGame = 2;
    g_ultimateBoard.reset();
    auto board = std::make_shared<ObstacleBoard>();
    auto players = MakePlayers();
    g_game = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
    g_rows = 6;
    g_cols = 6;
    LayoutGrid(hwnd);
    ResizeForGame(hwnd);
    UpdateScreen(hwnd);
}

void UpdateModeButton() {
    if (!g_modeBtn) return;
    SetWindowTextA(g_modeBtn, g_vsRandom ? "Mode: Human vs Random" : "Mode: Human vs Human");
}

void RestartCurrent(HWND hwnd) {
    if (g_currentGame == 1) StartUltimate(hwnd);
    else if (g_currentGame == 2) StartObstacle(hwnd);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowA("BUTTON", "Ultimate", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                      20, 15, 100, 30, hwnd, reinterpret_cast<HMENU>(1), nullptr, nullptr);
        CreateWindowA("BUTTON", "Obstacles", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                      130, 15, 100, 30, hwnd, reinterpret_cast<HMENU>(2), nullptr, nullptr);
        g_modeBtn = CreateWindowA("BUTTON", "Mode: Human vs Random", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                  20, 52, 210, 28, hwnd, reinterpret_cast<HMENU>(3), nullptr, nullptr);
        g_status = CreateWindowA("STATIC", "Choose a game.", WS_VISIBLE | WS_CHILD,
                                 20, 84, 390, 18, hwnd, nullptr, nullptr, nullptr);

        g_font = CreateFontA(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        UpdateModeButton();
        StartObstacle(hwnd); // default
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wp);
        if (id == 1) { StartUltimate(hwnd); return 0; }
        if (id == 2) { StartObstacle(hwnd); return 0; }
        if (id == 3) {
            g_vsRandom = !g_vsRandom;
            UpdateModeButton();
            RestartCurrent(hwnd);
            return 0;
        }

        if (id >= 100 && g_game && g_game->get_status() == bgf::GameStatus::IN_PROGRESS) {
            if (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                return 0;
            }

            const int idx = id - 100;
            const int row = idx / g_cols;
            const int col = idx % g_cols;
            if (row < 0 || row >= g_rows || col < 0 || col >= g_cols) return 0;

            const char sym = g_game->get_current_player().get_symbol();
            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                while (g_game->get_status() == bgf::GameStatus::IN_PROGRESS &&
                       g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                    g_game->step_ai();
                }
                UpdateScreen(hwnd);
            }
            return 0;
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_font) {
            DeleteObject(g_font);
            g_font = nullptr;
        }
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    const char* cls = "Part1GamesWin32";
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = cls;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        cls, "CS213 Part 1 - Ultimate & Obstacles (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 520,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
