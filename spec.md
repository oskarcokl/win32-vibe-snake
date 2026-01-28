# Win32 Snake Game Specification

## Overview
A classic Snake game built using the Win32 API and GDI for graphics rendering, targeting Windows 10 and later.

---

## Technical Requirements

| Attribute | Value |
|-----------|-------|
| Platform | Windows 10+ |
| Graphics API | GDI (Graphics Device Interface) |
| Window Mode | Fixed size, non-resizable |
| Language | C++ with Win32 API |
| C++ Standard | C++11/14 |
| Compiler | MSVC (Microsoft Visual C++) |
| Structure | Single file (main.cpp) |

---

## Game Window

| Attribute | Value |
|-----------|-------|
| Grid Size | 30 columns × 20 rows |
| Cell Size | 20 × 20 pixels |
| Window Size | 600 × 400 pixels (client area) |

---

## Visual Style

- **Theme:** Modern dark
- **Background:** Dark gray
- **Snake Body:** Vibrant color (e.g., bright green or cyan)
- **Snake Head:** Different color than body (e.g., lighter shade or contrasting color)
- **Regular Food:** Distinct vibrant color (e.g., red or orange)
- **Power-up Food:** Visually distinct from regular food (e.g., golden/yellow)
- **Rendering:** Simple filled rectangles (blocks)

---

## Controls

| Key | Action |
|-----|--------|
| Arrow Keys | Change snake direction |
| W/A/S/D | Change snake direction (alternative) |
| P or Space | Pause/Resume game |
| R | Restart game |
| Any Key | Start game (from menu) |

---

## Gameplay Mechanics

### Snake
- **Starting Length:** 3 segments
- **Starting Position:** Center of grid
- **Starting Direction:** Random or rightward
- **Movement:** Grid-based, one cell per tick

### Collision Rules
- **Wall Collision:** Game Over (no wrap-around)
- **Self Collision:** Game Over
- **Food Collision:** Snake grows by 1 segment, score increases

### Difficulty Progression
- Snake speed increases as it grows longer
- Base tick rate slows down progressively (e.g., every 5 segments eaten)

### Food Spawning
- One food item on screen at a time
- New food spawns immediately after previous is eaten
- Food spawns on random empty cell (not on snake)

---

## Power-Up System

### Score Multiplier Power-Up
| Attribute | Value |
|-----------|-------|
| Spawn Chance | 10% (instead of regular food) |
| Effect | 2× score multiplier |
| Duration | 5 seconds |
| Visual | Distinct color (golden/yellow) |

- When active, all food eaten gives double points
- Visual indicator when multiplier is active (e.g., flashing score or border effect)

---

## Scoring

| Event | Points |
|-------|--------|
| Eat regular food | 10 points |
| Eat food during 2× multiplier | 20 points |
| Eat power-up food | 10 points (+ activates multiplier) |

- Score displayed during gameplay
- No high score persistence (session only, not saved)

---

## Audio

- **Sound System:** Windows Beep API or PlaySound with system sounds
- **Eat Food:** Short beep
- **Eat Power-up:** Different tone
- **Game Over:** Distinct sound

---

## Game States

### 1. Menu Screen
- Game title displayed
- "Press any key to start" prompt
- Clean, minimal design

### 2. Playing
- Snake moves continuously
- Score displayed
- Active power-up indicator (when applicable)

### 3. Paused
- "PAUSED" overlay text
- Game state frozen
- Press P/Space to resume

### 4. Game Over
- "GAME OVER" overlay
- Final score displayed
- "Press R to restart" or "Press any key for menu"
- Snake remains visible on screen

---

## State Flow Diagram

```
┌─────────┐
│  Menu   │
└────┬────┘
     │ Any Key
     ▼
┌─────────┐ P/Space ┌─────────┐
│ Playing │◄───────►│ Paused  │
└────┬────┘         └─────────┘
     │ Collision
     ▼
┌─────────┐
│Game Over│
└────┬────┘
     │ R / Any Key
     ▼
   Menu or Restart
```

---

## Implementation Notes

### Main Loop
1. Process Windows messages
2. Handle input
3. Update game state (on tick timer)
4. Render frame
5. Repeat

### Timing
- Use `SetTimer()` or `QueryPerformanceCounter()` for game tick
- Initial tick rate ~150ms (adjustable for difficulty)

### Rendering
- Double-buffered rendering to prevent flicker
- Draw to memory DC, then BitBlt to screen

### Data Structures
- Snake: Array or linked list of grid coordinates
- Direction: Enum (Up, Down, Left, Right)
- Game State: Enum (Menu, Playing, Paused, GameOver)

---

## Build

### File Structure

```
win32-snake/
├── spec.md           # This specification
└── main.cpp          # Complete game in single file
```

### Compilation

Compile using MSVC from Developer Command Prompt:

```cmd
cl /EHsc /W4 /O2 main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake.exe
```

**Compiler flags:**
- `/EHsc` - C++ exception handling
- `/W4` - High warning level
- `/O2` - Optimize for speed
- `/Fe:snake.exe` - Output executable name

**Linked libraries:**
- `user32.lib` - Window management, input
- `gdi32.lib` - Graphics rendering
- `winmm.lib` - Sound (Beep/PlaySound)

### Debug Build

```cmd
cl /EHsc /W4 /Zi /Od main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake_debug.exe
```

- `/Zi` - Debug information
- `/Od` - Disable optimization (for debugging)

---

## Summary

A straightforward Win32 Snake game with:
- Classic gameplay with wall-kills-you rules
- Progressive difficulty
- Score multiplier power-up (10% spawn, 5-second 2× bonus)
- Modern dark visual theme
- Pause, restart, and menu functionality
- Basic sound feedback
