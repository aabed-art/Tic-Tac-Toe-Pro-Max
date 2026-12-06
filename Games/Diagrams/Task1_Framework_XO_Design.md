# Task 1 — Game Framework Design (XO)

## Deliverable
- `Games/Diagrams/Task1_Framework_XO_UML.puml` — UML class diagram of the framework (`bgf`) and XO extension classes.
- This document — written explanation of the framework design and how it was extended to build XO in **both versions** (Console and Windows GUI).

Source of truth (unchanged framework + XO example):
- `Games/Framework/BoardGame_Framework.h`
- `Games/Framework/XO_Game.h`
- `Games/Framework/XO_Game.cpp`
- `Games/Framework/main.cpp`
- `Games/Framework/XO_Windows.cpp`

## 1. Framework overview (given)

The framework is in namespace `bgf` and is fully templated on the cell symbol type `T`. It separates game logic, player decisions, presentation, and turn control so new games can be added without modifying `BoardGame_Framework.h` (Open/Closed Principle).

### Core types
- **`Move<T>`**: represents one action. Stores target `(x, y)` and `symbol`. It also supports piece-moving games via an optional `origin` (`from_x, from_y`), while normal placement games leave origin empty.
- **`PlayerType` / `GameStatus`**: enums for player kind (`HUMAN`, `RANDOM`, `AI`) and game state (`IN_PROGRESS`, `WIN`, `LOSE`, `DRAW`).
- **`Board<T>` (abstract)**: owns the `rows x columns` grid, blank-initialized state, and `n_moves`. Mandatory rules to implement per game:
  - `update_board(move)` — validate/apply a move
  - `is_win(player)` — win condition
  - `is_draw(player)` — draw condition
  Optional hooks used by specific games/AI:
  - `is_lose(player)` (default `false`)
  - `undo_move(move)`, `clone()`, `get_valid_moves(symbol)` (enable Random/Minimax search)
  - `get_display_matrix()` (can hide real state, e.g. Memory Tic-Tac-Toe)

### Players
- **`Player<T>`**: stores name/symbol/type and a non-owning `const Board<T>*` (`boardPtr`) set by the engine. Human players do not choose moves themselves; `choose_move()` returns `nullopt` by default.
- **`RandomPlayer<T>`**: inherits `Player<T>` and overrides `choose_move()` to pick uniformly from `board.get_valid_moves(symbol)`. It works automatically for any board that implements `get_valid_moves()`.

### UI
- **`UI<T>` (abstract interface)**: isolates I/O from rules. Declares `display_message`, `display_board_matrix`, `setup_players`, `get_human_move`.
- **`ConsoleUI<T>`**: reusable terminal implementation for message/grid display and input helpers (`prompt_player_name`, `prompt_player_type`). Game-specific console UIs extend it to build the right player objects and parse game-specific moves.

### Controller
- **`GameEngine<T>`**: owns/coordinates `Board<T>`, two `Player<T>` instances, and optional `UI<T>`. It binds players to the board, tracks `current_turn`, `status`, and `status_message`.
  - `submit_move(move)`: validates via `board.update_board()`, checks win/lose/draw, updates status/message, or advances turn.
  - `step_ai()`: if current player is non-human, asks `choose_move()` and submits it (used by GUI and safe for turn stepping).
  - `run()`: blocking console loop (display board -> fetch human/UI or AI move -> submit -> repeat -> show result).
  - `GameEngine<T>` is intentionally **not inherited**; it is generic for all games.

## 2. How XO extends the framework (no framework changes)

XO is implemented by binding the template to `char` and adding only XO-specific classes/files.

### `XOBoard : bgf::Board<char>` (`XO_Game.h/.cpp`)
- Uses a 3x3 board with blank `' '`.
- `update_board`: rejects out-of-bounds/occupied cells; otherwise writes symbol and increments `n_moves`.
- `undo_move`: restores a cell to blank and decrements `n_moves` (needed for minimax search).
- `is_win`: checks 3 rows, 3 columns, and 2 diagonals for the player's symbol.
- `is_draw`: `n_moves == 9` and not a win.
- `clone()`: deep-copies the board state (`make_unique<XOBoard>(*this)`) so AI can simulate safely.
- `get_valid_moves(symbol)`: returns all empty cells as `Move<char>`.

### `XOMinimaxPlayer : bgf::Player<char>`
- Constructed as an AI player (`PlayerType::AI`).
- `choose_move()` clones the real board, evaluates each legal move with recursive `minimax`, applies/undoes moves on the simulated board, and returns the best-scoring move.
- Scoring uses win/loss/draw with depth adjustment (`10 - depth` / `depth - 10`) to prefer faster wins and slower losses.
- It uses framework hooks (`clone`, `get_valid_moves`, `update_board`, `undo_move`, `is_win`, `is_draw`) and contains no console I/O.

### `XOConsoleUI : bgf::ConsoleUI<char>`
- Reuses `ConsoleUI<char>` grid/message behavior (`cell_width = 3`).
- `setup_players()` prompts names/types and creates:
  - `Player<char>` for Human
  - `RandomPlayer<char>` for Random
  - `XOMinimaxPlayer` for Smart AI
- `get_human_move()` reads and validates `x y` in `[0,2]` and returns `bgf::Move<char>(x, y, player.get_symbol())`.

## 3. Both XO versions

### Version A — Console (`main.cpp`)
Wiring:
1. Create `XOConsoleUI` (`shared_ptr`).
2. Create `XOBoard`.
3. `ui->setup_players()` creates X/O players (Human/Random/AI).
4. Construct `bgf::GameEngine<char>(board, players, ui)`.
5. Call `game.run()`.

Runtime flow:
- `GameEngine::run()` displays the board via `UI`.
- On a human turn it calls `ui->get_human_move()`.
- On AI/random turn it calls `player->choose_move()`.
- It submits moves through `submit_move()`, redraws after each accepted move, and prints `status_message` at the end.
- The same engine logic is reused; only XO rules/UI/player classes are XO-specific.

### Version B — Windows GUI (`XO_Windows.cpp`, WinMain)
Wiring:
1. Win32 window creates controls (mode buttons, status label, 3x3 button grid) in `WM_CREATE`.
2. `StartGame(hwnd, vsAI)` creates `XOBoard`, human Player X, and either `XOMinimaxPlayer` or human Player O.
3. Construct `bgf::GameEngine<char>(board, {p1,p2}, nullptr)` (no console UI object).
4. Store engine in `g_game` and call `UpdateScreen()`.

Runtime flow:
- On grid button click (`WM_COMMAND`, IDs 100-108): compute row/col, build `bgf::Move<char>(row,col,current_symbol)`.
- Call `g_game->submit_move(move)`; if accepted, call `g_game->step_ai()`.
- `UpdateScreen()` reads `g_game->get_board().get_display_matrix()` and `status/current player` from the engine, updates button labels, and shows a game-over `MessageBoxA`.
- This is event-driven (no blocking `run()` loop), but it uses the **same board rules, same AI player, and same GameEngine** as the console version.

## 4. OOP principles demonstrated (APIE)

- **Abstraction**: `Board<T>`, `UI<T>`, and `Move<T>` define the generic game contract; XO implements only XO behavior.
- **Polymorphism**: `GameEngine<T>` works through base `Board<T>`/`Player<T>`/`UI<T>` pointers and calls virtual methods (`update_board`, `choose_move`, `display_board_matrix`, etc.).
- **Inheritance**: `XOBoard` extends `Board<char>`, `XOMinimaxPlayer` extends `Player<char>`, `XOConsoleUI` extends `ConsoleUI<char>` (which implements `UI<char>`).
- **Encapsulation**: board state (`board`, `rows`, `columns`, `n_moves`) is protected/managed by board methods; engine owns turn/status state; XO AI hides minimax details behind `choose_move()`.

## 5. Why this satisfies the assignment

- The framework is reused as-is (`BoardGame_Framework.h` not modified).
- XO is added by extension classes only.
- The same XO rules/AI/engine are used in two front ends: Console (`main.cpp` + `XOConsoleUI` + `run()`) and Windows GUI (`XO_Windows.cpp` + `submit_move()`/`step_ai()`).
- The UML shows the framework classes, XO classes, inheritance, and runtime relationships used by both versions.
