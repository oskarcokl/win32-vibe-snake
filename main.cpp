// Win32 Snake Game
// A classic Snake game built using the Win32 API and GDI

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <cstdlib>
#include <ctime>

// ============================================================================
// Constants
// ============================================================================

// Grid dimensions
constexpr int GRID_WIDTH = 30;
constexpr int GRID_HEIGHT = 20;
constexpr int CELL_SIZE = 20;

// Window dimensions (client area)
constexpr int WINDOW_WIDTH = GRID_WIDTH * CELL_SIZE;   // 600
constexpr int WINDOW_HEIGHT = GRID_HEIGHT * CELL_SIZE; // 400

// Colors (0x00BBGGRR format)
#define CLR_BACKGROUND    0x001E1E1E
#define CLR_SNAKE_BODY    0x00C8C800
#define CLR_SNAKE_HEAD    0x00FFFF64
#define CLR_FOOD_REGULAR  0x005050FF
#define CLR_FOOD_POWERUP  0x0000C8FF
#define CLR_TEXT          0x00FFFFFF

// Timer
constexpr UINT_PTR TIMER_GAME = 1;
constexpr int INITIAL_TICK_INTERVAL = 150;
constexpr int MIN_TICK_INTERVAL = 50;

// Power-up
constexpr int POWERUP_CHANCE_PERCENT = 10;
constexpr DWORD POWERUP_DURATION_MS = 5000;

// ============================================================================
// Enums
// ============================================================================

enum Direction { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
enum GameState { STATE_MENU, STATE_PLAYING, STATE_PAUSED, STATE_GAMEOVER };
enum FoodType { FOOD_REGULAR, FOOD_POWERUP };

// ============================================================================
// Data Structures
// ============================================================================

struct Point {
    int x;
    int y;
    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

constexpr int INPUT_QUEUE_SIZE = 2;

struct Game {
    GameState state;
    Point snake[GRID_WIDTH * GRID_HEIGHT]; // Max possible length
    int snakeLength;
    Direction direction;
    Direction inputQueue[INPUT_QUEUE_SIZE]; // Buffered inputs for fast turns
    int inputQueueCount;
    Point food;
    FoodType foodType;
    int score;
    bool multiplierActive;
    DWORD multiplierEndTime;
    int tickInterval;
};

// ============================================================================
// Globals
// ============================================================================

Game g;
HWND g_hwnd = NULL;
HDC g_hdcMem = NULL;
HBITMAP g_hbmMem = NULL;
HBITMAP g_hbmOld = NULL;

// ============================================================================
// Forward Declarations
// ============================================================================

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void ResetGame();
void StartGame();
void QueueDirection(Direction dir);
void SpawnFood();
bool IsOnSnake(Point p);
void UpdateGame();
void GameOver();
void Render(HDC hdc);
void RenderMenu(HDC hdc);
void RenderGame(HDC hdc);
void RenderPauseOverlay(HDC hdc);
void RenderGameOverOverlay(HDC hdc);
RECT CellToRect(Point p);
void PlayEatSound();
void PlayPowerUpSound();
void PlayGameOverSound();

// ============================================================================
// Entry Point
// ============================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // Seed random number generator
    srand(static_cast<unsigned>(time(NULL)));

    // Register window class
    const wchar_t CLASS_NAME[] = L"SnakeWindowClass";

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = NULL; // We handle background painting

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"Window class registration failed", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    // Calculate window size for exact client area
    RECT rect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rect, style, FALSE);

    int windowWidth = rect.right - rect.left;
    int windowHeight = rect.bottom - rect.top;

    // Center window on screen
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenWidth - windowWidth) / 2;
    int posY = (screenHeight - windowHeight) / 2;

    // Create window
    g_hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Snake",
        style,
        posX, posY,
        windowWidth, windowHeight,
        NULL, NULL, hInstance, NULL
    );

    if (!g_hwnd) {
        MessageBoxW(NULL, L"Window creation failed", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}

// ============================================================================
// Window Procedure
// ============================================================================

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Create double-buffer
        HDC hdc = GetDC(hwnd);
        g_hdcMem = CreateCompatibleDC(hdc);
        g_hbmMem = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
        g_hbmOld = static_cast<HBITMAP>(SelectObject(g_hdcMem, g_hbmMem));
        ReleaseDC(hwnd, hdc);

        // Initialize game
        ResetGame();
        return 0;
    }

    case WM_DESTROY: {
        // Clean up timer
        KillTimer(hwnd, TIMER_GAME);

        // Clean up double-buffer
        SelectObject(g_hdcMem, g_hbmOld);
        DeleteObject(g_hbmMem);
        DeleteDC(g_hdcMem);

        PostQuitMessage(0);
        return 0;
    }

    case WM_ERASEBKGND:
        // Prevent default background erase (we handle it in WM_PAINT)
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Render to memory DC
        Render(g_hdcMem);

        // Copy to screen
        BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, g_hdcMem, 0, 0, SRCCOPY);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_TIMER: {
        if (wParam == TIMER_GAME && g.state == STATE_PLAYING) {
            UpdateGame();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_KEYDOWN: {
        switch (g.state) {
        case STATE_MENU:
            // Any key starts the game
            StartGame();
            InvalidateRect(hwnd, NULL, FALSE);
            break;

        case STATE_PLAYING:
            switch (wParam) {
            case VK_UP:
            case 'W':
            case 'w':
                QueueDirection(DIR_UP);
                break;
            case VK_DOWN:
            case 'S':
            case 's':
                QueueDirection(DIR_DOWN);
                break;
            case VK_LEFT:
            case 'A':
            case 'a':
                QueueDirection(DIR_LEFT);
                break;
            case VK_RIGHT:
            case 'D':
            case 'd':
                QueueDirection(DIR_RIGHT);
                break;
            case VK_SPACE:
            case 'P':
            case 'p':
                g.state = STATE_PAUSED;
                KillTimer(hwnd, TIMER_GAME);
                InvalidateRect(hwnd, NULL, FALSE);
                break;
            }
            break;

        case STATE_PAUSED:
            switch (wParam) {
            case VK_SPACE:
            case 'P':
            case 'p':
                g.state = STATE_PLAYING;
                SetTimer(hwnd, TIMER_GAME, g.tickInterval, NULL);
                InvalidateRect(hwnd, NULL, FALSE);
                break;
            }
            break;

        case STATE_GAMEOVER:
            switch (wParam) {
            case 'R':
            case 'r':
                ResetGame();
                StartGame();
                InvalidateRect(hwnd, NULL, FALSE);
                break;
            default:
                ResetGame();
                InvalidateRect(hwnd, NULL, FALSE);
                break;
            }
            break;
        }
        return 0;
    }

    case WM_KILLFOCUS:
        // Pause game when window loses focus
        if (g.state == STATE_PLAYING) {
            g.state = STATE_PAUSED;
            KillTimer(hwnd, TIMER_GAME);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

// ============================================================================
// Game Logic
// ============================================================================

void ResetGame() {
    g.state = STATE_MENU;
    g.snakeLength = 3;

    // Position snake at center, facing right
    int centerX = GRID_WIDTH / 2;
    int centerY = GRID_HEIGHT / 2;
    g.snake[0] = { centerX, centerY };
    g.snake[1] = { centerX - 1, centerY };
    g.snake[2] = { centerX - 2, centerY };

    g.direction = DIR_RIGHT;
    g.inputQueueCount = 0;
    g.score = 0;
    g.multiplierActive = false;
    g.multiplierEndTime = 0;
    g.tickInterval = INITIAL_TICK_INTERVAL;

    SpawnFood();
}

void StartGame() {
    g.state = STATE_PLAYING;
    SetTimer(g_hwnd, TIMER_GAME, g.tickInterval, NULL);
}

Direction GetEffectiveDirection() {
    // Returns the direction that will be active after processing queued inputs
    if (g.inputQueueCount > 0) {
        return g.inputQueue[g.inputQueueCount - 1];
    }
    return g.direction;
}

bool IsOpposite(Direction a, Direction b) {
    return (a == DIR_UP && b == DIR_DOWN) ||
           (a == DIR_DOWN && b == DIR_UP) ||
           (a == DIR_LEFT && b == DIR_RIGHT) ||
           (a == DIR_RIGHT && b == DIR_LEFT);
}

void QueueDirection(Direction dir) {
    // Get the direction we'd be moving in after all queued inputs
    Direction effective = GetEffectiveDirection();

    // Don't allow 180-degree turns
    if (IsOpposite(dir, effective)) {
        return;
    }

    // Don't queue the same direction twice in a row
    if (dir == effective) {
        return;
    }

    // Add to queue if there's space
    if (g.inputQueueCount < INPUT_QUEUE_SIZE) {
        g.inputQueue[g.inputQueueCount] = dir;
        g.inputQueueCount++;
    }
}

void SpawnFood() {
    // Determine food type: 10% chance for power-up
    g.foodType = (rand() % 100 < POWERUP_CHANCE_PERCENT) ? FOOD_POWERUP : FOOD_REGULAR;

    // Find random empty cell
    do {
        g.food.x = rand() % GRID_WIDTH;
        g.food.y = rand() % GRID_HEIGHT;
    } while (IsOnSnake(g.food));
}

bool IsOnSnake(Point p) {
    for (int i = 0; i < g.snakeLength; i++) {
        if (g.snake[i] == p) {
            return true;
        }
    }
    return false;
}

void UpdateGame() {
    // Apply next direction from input queue
    if (g.inputQueueCount > 0) {
        g.direction = g.inputQueue[0];
        // Shift queue
        for (int i = 1; i < g.inputQueueCount; i++) {
            g.inputQueue[i - 1] = g.inputQueue[i];
        }
        g.inputQueueCount--;
    }

    // Calculate new head position
    Point newHead = g.snake[0];
    switch (g.direction) {
    case DIR_UP:    newHead.y--; break;
    case DIR_DOWN:  newHead.y++; break;
    case DIR_LEFT:  newHead.x--; break;
    case DIR_RIGHT: newHead.x++; break;
    }

    // Check wall collision
    if (newHead.x < 0 || newHead.x >= GRID_WIDTH ||
        newHead.y < 0 || newHead.y >= GRID_HEIGHT) {
        GameOver();
        return;
    }

    // Check self collision
    for (int i = 0; i < g.snakeLength; i++) {
        if (newHead == g.snake[i]) {
            GameOver();
            return;
        }
    }

    // Check food collision
    bool ateFood = (newHead == g.food);
    if (ateFood) {
        // Calculate score
        int points = 10;
        if (g.multiplierActive) {
            points = 20;
        }
        g.score += points;

        // Handle power-up
        if (g.foodType == FOOD_POWERUP) {
            g.multiplierActive = true;
            g.multiplierEndTime = GetTickCount() + POWERUP_DURATION_MS;
            PlayPowerUpSound();
        } else {
            PlayEatSound();
        }

        // Update speed (every 5 segments eaten)
        int speedLevel = (g.snakeLength - 3) / 5;
        g.tickInterval = INITIAL_TICK_INTERVAL - speedLevel * 10;
        if (g.tickInterval < MIN_TICK_INTERVAL) {
            g.tickInterval = MIN_TICK_INTERVAL;
        }
        KillTimer(g_hwnd, TIMER_GAME);
        SetTimer(g_hwnd, TIMER_GAME, g.tickInterval, NULL);

        // Spawn new food
        SpawnFood();
    }

    // Move snake
    if (ateFood) {
        // Grow: shift all segments down and add new head
        for (int i = g.snakeLength; i > 0; i--) {
            g.snake[i] = g.snake[i - 1];
        }
        g.snakeLength++;
    } else {
        // Move: shift all segments down (losing tail) and add new head
        for (int i = g.snakeLength - 1; i > 0; i--) {
            g.snake[i] = g.snake[i - 1];
        }
    }
    g.snake[0] = newHead;

    // Check multiplier expiration
    if (g.multiplierActive && GetTickCount() > g.multiplierEndTime) {
        g.multiplierActive = false;
    }
}

void GameOver() {
    g.state = STATE_GAMEOVER;
    KillTimer(g_hwnd, TIMER_GAME);
    PlayGameOverSound();
}

// ============================================================================
// Rendering
// ============================================================================

RECT CellToRect(Point p) {
    RECT r;
    r.left = p.x * CELL_SIZE;
    r.top = p.y * CELL_SIZE;
    r.right = (p.x + 1) * CELL_SIZE;
    r.bottom = (p.y + 1) * CELL_SIZE;
    return r;
}

void Render(HDC hdc) {
    // Clear background
    HBRUSH bgBrush = CreateSolidBrush(CLR_BACKGROUND);
    RECT clientRect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    FillRect(hdc, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    switch (g.state) {
    case STATE_MENU:
        RenderMenu(hdc);
        break;
    case STATE_PLAYING:
        RenderGame(hdc);
        break;
    case STATE_PAUSED:
        RenderGame(hdc);
        RenderPauseOverlay(hdc);
        break;
    case STATE_GAMEOVER:
        RenderGame(hdc);
        RenderGameOverOverlay(hdc);
        break;
    }
}

void RenderGame(HDC hdc) {
    // Draw food
    COLORREF foodColor = (g.foodType == FOOD_POWERUP) ? CLR_FOOD_POWERUP : CLR_FOOD_REGULAR;
    HBRUSH foodBrush = CreateSolidBrush(foodColor);
    RECT foodRect = CellToRect(g.food);
    FillRect(hdc, &foodRect, foodBrush);
    DeleteObject(foodBrush);

    // Draw snake body (from tail to segment 1)
    HBRUSH bodyBrush = CreateSolidBrush(CLR_SNAKE_BODY);
    for (int i = 1; i < g.snakeLength; i++) {
        RECT segRect = CellToRect(g.snake[i]);
        FillRect(hdc, &segRect, bodyBrush);
    }
    DeleteObject(bodyBrush);

    // Draw snake head
    HBRUSH headBrush = CreateSolidBrush(CLR_SNAKE_HEAD);
    RECT headRect = CellToRect(g.snake[0]);
    FillRect(hdc, &headRect, headBrush);
    DeleteObject(headBrush);

    // Draw score
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_TEXT);
    HFONT scoreFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, scoreFont));

    wchar_t scoreText[64];
    if (g.multiplierActive) {
        wsprintfW(scoreText, L"Score: %d (2x)", g.score);
    } else {
        wsprintfW(scoreText, L"Score: %d", g.score);
    }
    TextOutW(hdc, 10, 10, scoreText, lstrlenW(scoreText));

    SelectObject(hdc, oldFont);
    DeleteObject(scoreFont);

    // Draw multiplier indicator border if active
    if (g.multiplierActive) {
        HPEN goldPen = CreatePen(PS_SOLID, 3, CLR_FOOD_POWERUP);
        HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, goldPen));
        HBRUSH nullBrush = static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
        HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, nullBrush));
        Rectangle(hdc, 2, 2, WINDOW_WIDTH - 2, WINDOW_HEIGHT - 2);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(goldPen);
    }
}

void RenderMenu(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_SNAKE_HEAD);

    // Title
    HFONT titleFont = CreateFontW(72, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, titleFont));

    const wchar_t* title = L"SNAKE";
    SIZE titleSize;
    GetTextExtentPoint32W(hdc, title, lstrlenW(title), &titleSize);
    int titleX = (WINDOW_WIDTH - titleSize.cx) / 2;
    int titleY = WINDOW_HEIGHT / 2 - 60;
    TextOutW(hdc, titleX, titleY, title, lstrlenW(title));

    SelectObject(hdc, oldFont);
    DeleteObject(titleFont);

    // Prompt
    SetTextColor(hdc, CLR_TEXT);
    HFONT promptFont = CreateFontW(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    oldFont = static_cast<HFONT>(SelectObject(hdc, promptFont));

    const wchar_t* prompt = L"Press any key to start";
    SIZE promptSize;
    GetTextExtentPoint32W(hdc, prompt, lstrlenW(prompt), &promptSize);
    int promptX = (WINDOW_WIDTH - promptSize.cx) / 2;
    int promptY = WINDOW_HEIGHT / 2 + 20;
    TextOutW(hdc, promptX, promptY, prompt, lstrlenW(prompt));

    SelectObject(hdc, oldFont);
    DeleteObject(promptFont);
}

void RenderPauseOverlay(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_TEXT);

    // PAUSED text
    HFONT pauseFont = CreateFontW(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, pauseFont));

    const wchar_t* paused = L"PAUSED";
    SIZE pausedSize;
    GetTextExtentPoint32W(hdc, paused, lstrlenW(paused), &pausedSize);
    int pausedX = (WINDOW_WIDTH - pausedSize.cx) / 2;
    int pausedY = WINDOW_HEIGHT / 2 - 40;
    TextOutW(hdc, pausedX, pausedY, paused, lstrlenW(paused));

    SelectObject(hdc, oldFont);
    DeleteObject(pauseFont);

    // Resume prompt
    HFONT promptFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    oldFont = static_cast<HFONT>(SelectObject(hdc, promptFont));

    const wchar_t* prompt = L"Press P or Space to continue";
    SIZE promptSize;
    GetTextExtentPoint32W(hdc, prompt, lstrlenW(prompt), &promptSize);
    int promptX = (WINDOW_WIDTH - promptSize.cx) / 2;
    int promptY = WINDOW_HEIGHT / 2 + 20;
    TextOutW(hdc, promptX, promptY, prompt, lstrlenW(prompt));

    SelectObject(hdc, oldFont);
    DeleteObject(promptFont);
}

void RenderGameOverOverlay(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_FOOD_REGULAR);

    // GAME OVER text
    HFONT gameOverFont = CreateFontW(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, gameOverFont));

    const wchar_t* gameOver = L"GAME OVER";
    SIZE gameOverSize;
    GetTextExtentPoint32W(hdc, gameOver, lstrlenW(gameOver), &gameOverSize);
    int gameOverX = (WINDOW_WIDTH - gameOverSize.cx) / 2;
    int gameOverY = WINDOW_HEIGHT / 2 - 60;
    TextOutW(hdc, gameOverX, gameOverY, gameOver, lstrlenW(gameOver));

    SelectObject(hdc, oldFont);
    DeleteObject(gameOverFont);

    // Final score
    SetTextColor(hdc, CLR_TEXT);
    HFONT scoreFont = CreateFontW(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    oldFont = static_cast<HFONT>(SelectObject(hdc, scoreFont));

    wchar_t scoreText[64];
    wsprintfW(scoreText, L"Final Score: %d", g.score);
    SIZE scoreSize;
    GetTextExtentPoint32W(hdc, scoreText, lstrlenW(scoreText), &scoreSize);
    int scoreX = (WINDOW_WIDTH - scoreSize.cx) / 2;
    int scoreY = WINDOW_HEIGHT / 2;
    TextOutW(hdc, scoreX, scoreY, scoreText, lstrlenW(scoreText));

    SelectObject(hdc, oldFont);
    DeleteObject(scoreFont);

    // Restart prompt
    HFONT promptFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    oldFont = static_cast<HFONT>(SelectObject(hdc, promptFont));

    const wchar_t* prompt = L"Press R to restart";
    SIZE promptSize;
    GetTextExtentPoint32W(hdc, prompt, lstrlenW(prompt), &promptSize);
    int promptX = (WINDOW_WIDTH - promptSize.cx) / 2;
    int promptY = WINDOW_HEIGHT / 2 + 50;
    TextOutW(hdc, promptX, promptY, prompt, lstrlenW(prompt));

    SelectObject(hdc, oldFont);
    DeleteObject(promptFont);
}

// ============================================================================
// Audio
// ============================================================================

void PlayEatSound() {
    Beep(800, 50);
}

void PlayPowerUpSound() {
    Beep(1200, 100);
}

void PlayGameOverSound() {
    Beep(200, 300);
}
