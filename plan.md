# Win32 Snake Game - Implementation Plan

## Overview
This document outlines the implementation tasks required to build the Snake game as specified in `spec.md`.

---

## Phase 1: Project Foundation

### Task 1.1: Win32 Window Setup
**Goal:** Create a fixed-size window with proper styling

- [x] Include required headers (`windows.h`, `wingdi.h`, `mmsystem.h`)
- [x] Define window constants:
  - `GRID_WIDTH = 30`, `GRID_HEIGHT = 20`
  - `CELL_SIZE = 20`
  - `WINDOW_WIDTH = 600`, `WINDOW_HEIGHT = 400`
- [x] Implement `WinMain()` entry point
- [x] Register window class with `RegisterClassEx()`
- [x] Create window with `CreateWindowEx()`:
  - Style: `WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX` (non-resizable)
  - Adjust window size with `AdjustWindowRect()` to get exact 600×400 client area
- [x] Implement basic message loop with `GetMessage()`, `TranslateMessage()`, `DispatchMessage()`
- [x] Implement `WndProc()` with `WM_DESTROY` → `PostQuitMessage(0)`

**Verification:** Window opens at correct size and closes cleanly.

---

### Task 1.2: Double-Buffered Rendering Setup
**Goal:** Prevent flicker with off-screen buffer

- [x] Create memory DC and compatible bitmap in `WM_CREATE`:
  ```cpp
  HDC hdcMem = CreateCompatibleDC(hdc);
  HBITMAP hbmMem = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
  SelectObject(hdcMem, hbmMem);
  ```
- [x] Store DC/bitmap handles globally or in window user data
- [x] Implement `WM_PAINT`:
  - Draw to memory DC
  - `BitBlt()` to screen DC
- [x] Clean up resources in `WM_DESTROY`
- [x] Handle `WM_ERASEBKGND` → return 1 (prevent default erase)

**Verification:** Window renders without flicker when content changes.

---

## Phase 2: Core Data Structures

### Task 2.1: Define Enums and Constants
**Goal:** Establish type-safe game state representation

- [x] Define `Direction` enum:
  ```cpp
  enum Direction { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
  ```
- [x] Define `GameState` enum:
  ```cpp
  enum GameState { STATE_MENU, STATE_PLAYING, STATE_PAUSED, STATE_GAMEOVER };
  ```
- [x] Define `FoodType` enum:
  ```cpp
  enum FoodType { FOOD_REGULAR, FOOD_POWERUP };
  ```
- [x] Define color constants (RGB values):
  - Background: dark gray `RGB(30, 30, 30)`
  - Snake body: cyan `RGB(0, 200, 200)`
  - Snake head: light cyan `RGB(100, 255, 255)`
  - Regular food: red `RGB(255, 80, 80)`
  - Power-up food: gold `RGB(255, 200, 0)`
  - Text: white `RGB(255, 255, 255)`

**Verification:** Code compiles without errors.

---

### Task 2.2: Define Point/Coordinate Structure
**Goal:** Represent grid positions

- [x] Define `Point` struct:
  ```cpp
  struct Point {
      int x;
      int y;
      bool operator==(const Point& other) const {
          return x == other.x && y == other.y;
      }
  };
  ```

**Verification:** Points can be compared for equality.

---

### Task 2.3: Define Game State Structure
**Goal:** Centralize all game data

- [x] Define global or struct-based game state:
  ```cpp
  struct Game {
      GameState state;
      Point snake[600];      // Max possible length (30×20)
      int snakeLength;
      Direction direction;
      Direction nextDirection;  // Buffered input
      Point food;
      FoodType foodType;
      int score;
      bool multiplierActive;
      DWORD multiplierEndTime;
      int tickInterval;      // Current speed in ms
  };
  ```
- [x] Initialize global `Game g;`

**Verification:** Game struct holds all necessary state.

---

## Phase 3: Game Initialization

### Task 3.1: Implement Game Reset Function
**Goal:** Initialize/reset game to starting state

- [x] Implement `void ResetGame()`:
  - Set `state = STATE_MENU`
  - Set `snakeLength = 3`
  - Position snake at center: `(15, 10)`, `(14, 10)`, `(13, 10)`
  - Set `direction = DIR_RIGHT`
  - Set `nextDirection = DIR_RIGHT`
  - Set `score = 0`
  - Set `multiplierActive = false`
  - Set `tickInterval = 150` (initial speed)
  - Call `SpawnFood()`

**Verification:** Game resets to consistent initial state.

---

### Task 3.2: Implement Food Spawning
**Goal:** Place food on random empty cell

- [x] Implement `void SpawnFood()`:
  - Determine food type: 10% chance for `FOOD_POWERUP`, 90% `FOOD_REGULAR`
  - Generate random position until empty cell found:
    ```cpp
    do {
        food.x = rand() % GRID_WIDTH;
        food.y = rand() % GRID_HEIGHT;
    } while (IsOnSnake(food));
    ```
- [x] Implement `bool IsOnSnake(Point p)`:
  - Loop through snake segments, return true if any match

**Verification:** Food spawns on empty cells, never on snake.

---

## Phase 4: Input Handling

### Task 4.1: Implement Keyboard Input
**Goal:** Process arrow keys, WASD, and control keys

- [x] Handle `WM_KEYDOWN` in `WndProc()`:
  - **Menu state:** Any key → `state = STATE_PLAYING`, start timer
  - **Playing state:**
    - Arrow Up / W → set `nextDirection = DIR_UP` (if not DIR_DOWN)
    - Arrow Down / S → set `nextDirection = DIR_DOWN` (if not DIR_UP)
    - Arrow Left / A → set `nextDirection = DIR_LEFT` (if not DIR_RIGHT)
    - Arrow Right / D → set `nextDirection = DIR_RIGHT` (if not DIR_LEFT)
    - P / Space → `state = STATE_PAUSED`, kill timer
  - **Paused state:**
    - P / Space → `state = STATE_PLAYING`, restart timer
  - **Game Over state:**
    - R → call `ResetGame()`, `state = STATE_PLAYING`, start timer
    - Other key → call `ResetGame()` (returns to menu)
- [x] Use virtual key codes: `VK_UP`, `VK_DOWN`, `VK_LEFT`, `VK_RIGHT`, `VK_SPACE`
- [x] Use character codes for W/A/S/D/P/R (handle both upper and lower case)

**Verification:** All key bindings work as specified.

---

## Phase 5: Game Timer & Update Loop

### Task 5.1: Implement Game Timer
**Goal:** Control snake movement speed

- [x] Define timer ID: `#define TIMER_GAME 1`
- [x] Start timer when game begins:
  ```cpp
  SetTimer(hwnd, TIMER_GAME, g.tickInterval, NULL);
  ```
- [x] Handle `WM_TIMER` in `WndProc()`:
  - If `wParam == TIMER_GAME` and `state == STATE_PLAYING`:
    - Call `UpdateGame()`
    - Call `InvalidateRect(hwnd, NULL, FALSE)` to trigger repaint

**Verification:** Snake moves at regular intervals.

---

### Task 5.2: Implement Game Update Logic
**Goal:** Move snake, check collisions, handle food

- [x] Implement `void UpdateGame()`:
  1. Apply buffered direction: `direction = nextDirection`
  2. Calculate new head position based on direction
  3. Check wall collision → Game Over
  4. Check self collision → Game Over
  5. Check food collision:
     - If food eaten:
       - Increase score (10 or 20 if multiplier active)
       - Play sound
       - If power-up: activate multiplier, set end time
       - Don't remove tail (snake grows)
       - Call `SpawnFood()`
       - Update speed if needed
     - If no food:
       - Remove tail segment (snake moves)
  6. Insert new head at front of snake array
  7. Check multiplier expiration:
     - If `multiplierActive && GetTickCount() > multiplierEndTime`:
       - Set `multiplierActive = false`

**Verification:** Snake moves, eats food, grows, and dies correctly.

---

### Task 5.3: Implement Difficulty Progression
**Goal:** Speed up snake as it grows

- [x] After eating food, calculate new speed:
  ```cpp
  // Speed up every 5 segments
  int speedLevel = (snakeLength - 3) / 5;
  tickInterval = max(50, 150 - speedLevel * 10);
  ```
- [x] Update timer with new interval:
  ```cpp
  KillTimer(hwnd, TIMER_GAME);
  SetTimer(hwnd, TIMER_GAME, g.tickInterval, NULL);
  ```

**Verification:** Game gets progressively faster.

---

## Phase 6: Collision Detection

### Task 6.1: Implement Wall Collision
**Goal:** Detect when snake hits boundary

- [x] In `UpdateGame()`, after calculating new head:
  ```cpp
  if (newHead.x < 0 || newHead.x >= GRID_WIDTH ||
      newHead.y < 0 || newHead.y >= GRID_HEIGHT) {
      GameOver();
  }
  ```

**Verification:** Snake dies when hitting walls.

---

### Task 6.2: Implement Self Collision
**Goal:** Detect when snake hits itself

- [x] In `UpdateGame()`, check if new head overlaps any body segment:
  ```cpp
  for (int i = 0; i < snakeLength; i++) {
      if (newHead == snake[i]) {
          GameOver();
          return;
      }
  }
  ```

**Verification:** Snake dies when hitting itself.

---

### Task 6.3: Implement Game Over Handling
**Goal:** Transition to game over state

- [x] Implement `void GameOver()`:
  - Set `state = STATE_GAMEOVER`
  - Kill timer: `KillTimer(hwnd, TIMER_GAME)`
  - Play game over sound
  - Trigger repaint

**Verification:** Game stops and shows game over screen.

---

## Phase 7: Rendering

### Task 7.1: Implement Main Render Function
**Goal:** Draw current game state

- [x] Implement `void Render(HDC hdc)`:
  - Clear background with dark gray
  - Switch on `state`:
    - `STATE_MENU` → call `RenderMenu(hdc)`
    - `STATE_PLAYING` → call `RenderGame(hdc)`
    - `STATE_PAUSED` → call `RenderGame(hdc)`, then `RenderPauseOverlay(hdc)`
    - `STATE_GAMEOVER` → call `RenderGame(hdc)`, then `RenderGameOverOverlay(hdc)`

**Verification:** Correct screen renders for each state.

---

### Task 7.2: Implement Game Field Rendering
**Goal:** Draw snake, food, and score

- [x] Implement `void RenderGame(HDC hdc)`:
  1. **Draw food:**
     - Create brush with food color (red or gold)
     - Draw filled rectangle at food position
  2. **Draw snake body:**
     - Create brush with body color
     - Loop through segments 1 to snakeLength-1
     - Draw filled rectangle for each
  3. **Draw snake head:**
     - Create brush with head color
     - Draw filled rectangle at snake[0]
  4. **Draw score:**
     - Set text color to white, background transparent
     - Use `TextOut()` or `DrawText()` to show "Score: X"
     - Position at top-left corner
  5. **Draw multiplier indicator (if active):**
     - Show "2×" text or border effect

- [x] Helper to convert grid to pixels:
  ```cpp
  RECT CellToRect(Point p) {
      return { p.x * CELL_SIZE, p.y * CELL_SIZE,
               (p.x + 1) * CELL_SIZE, (p.y + 1) * CELL_SIZE };
  }
  ```

**Verification:** Snake and food render correctly at grid positions.

---

### Task 7.3: Implement Menu Screen
**Goal:** Display title and start prompt

- [x] Implement `void RenderMenu(HDC hdc)`:
  - Create large font for title
  - Draw "SNAKE" centered on screen
  - Create smaller font for prompt
  - Draw "Press any key to start" below title
  - Clean up font objects

**Verification:** Menu displays cleanly with readable text.

---

### Task 7.4: Implement Pause Overlay
**Goal:** Display pause indicator

- [x] Implement `void RenderPauseOverlay(HDC hdc)`:
  - Semi-transparent overlay (optional, or just text)
  - Draw "PAUSED" centered on screen
  - Draw "Press P or Space to continue"

**Verification:** Pause state is clearly visible.

---

### Task 7.5: Implement Game Over Overlay
**Goal:** Display final score and restart options

- [x] Implement `void RenderGameOverOverlay(HDC hdc)`:
  - Draw "GAME OVER" centered
  - Draw "Final Score: X"
  - Draw "Press R to restart"
  - Snake remains visible underneath

**Verification:** Game over screen shows score and instructions.

---

## Phase 8: Audio

### Task 8.1: Implement Sound Effects
**Goal:** Provide audio feedback

- [x] Implement `void PlayEatSound()`:
  ```cpp
  Beep(800, 50);  // High pitch, short duration
  ```
- [x] Implement `void PlayPowerUpSound()`:
  ```cpp
  Beep(1200, 100);  // Higher pitch, longer
  ```
- [x] Implement `void PlayGameOverSound()`:
  ```cpp
  Beep(200, 300);  // Low pitch, long duration
  ```
- [x] Call sounds at appropriate points in game logic

**Note:** `Beep()` is synchronous and may cause brief pauses. Consider `PlaySound()` with `SND_ASYNC` for non-blocking audio if needed.

**Verification:** Sounds play at correct moments.

---

## Phase 9: Final Integration

### Task 9.1: Wire Everything Together
**Goal:** Complete game loop integration

- [x] In `WM_CREATE`: Call `ResetGame()`, seed random: `srand((unsigned)time(NULL))`
- [x] In `WM_PAINT`: Call `Render()` with memory DC, then `BitBlt()`
- [x] In `WM_TIMER`: Call `UpdateGame()`, `InvalidateRect()`
- [x] In `WM_KEYDOWN`: Handle all input as specified
- [x] Ensure all state transitions work correctly

**Verification:** Full game loop functions end-to-end.

---

### Task 9.2: Handle Window Focus
**Goal:** Pause when window loses focus (optional polish)

- [x] Handle `WM_KILLFOCUS`:
  - If `state == STATE_PLAYING`, pause the game

**Verification:** Game pauses when user switches windows.

---

## Phase 10: Testing & Polish

### Task 10.1: Compile and Test
**Goal:** Verify all functionality

- [x] Compile with: `cl /EHsc /W4 /O2 main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake.exe`
- [x] Fix any compiler warnings
- [ ] Test checklist:
  - [ ] Window opens at correct size
  - [ ] Menu displays, any key starts game
  - [ ] Snake moves in all 4 directions
  - [ ] Arrow keys and WASD both work
  - [ ] Cannot reverse direction (180°)
  - [ ] Snake eats food and grows
  - [ ] Score increases correctly
  - [ ] Power-up appears ~10% of time
  - [ ] Multiplier doubles score for 5 seconds
  - [ ] Visual indicator when multiplier active
  - [ ] Snake speeds up as it grows
  - [ ] Wall collision ends game
  - [ ] Self collision ends game
  - [ ] Pause/resume works (P and Space)
  - [ ] Game over screen shows final score
  - [ ] R restarts game
  - [ ] Sounds play correctly
  - [ ] No flickering during gameplay

**Verification:** All spec requirements satisfied.

---

## Task Dependency Graph

```
Phase 1 (Window) ──────────────────────────────────┐
    │                                              │
    ▼                                              ▼
Phase 2 (Data Structures) ──► Phase 3 (Init) ──► Phase 5 (Timer/Update)
                                   │                    │
                                   ▼                    ▼
                            Phase 4 (Input) ◄──── Phase 6 (Collision)
                                   │                    │
                                   └────────┬───────────┘
                                            ▼
                                     Phase 7 (Rendering)
                                            │
                                            ▼
                                     Phase 8 (Audio)
                                            │
                                            ▼
                                     Phase 9 (Integration)
                                            │
                                            ▼
                                     Phase 10 (Testing)
```

---

## Summary

| Phase | Tasks | Description |
|-------|-------|-------------|
| 1 | 2 | Window creation, double buffering |
| 2 | 3 | Enums, structs, game state |
| 3 | 2 | Game reset, food spawning |
| 4 | 1 | Keyboard input handling |
| 5 | 3 | Timer, update loop, difficulty |
| 6 | 3 | Wall, self, game over collision |
| 7 | 5 | All rendering functions |
| 8 | 1 | Sound effects |
| 9 | 2 | Final integration |
| 10 | 1 | Testing and verification |

**Total: 23 tasks across 10 phases**

**Status: All implementation tasks complete. Manual testing required.**
