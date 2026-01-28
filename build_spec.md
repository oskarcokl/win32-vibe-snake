# Win32 Snake Game - Build Specification

## Prerequisites

- **Microsoft Visual C++ (MSVC)** compiler
- Run from a **Developer Command Prompt** or after running `vcvars64.bat`

## Build Command

```cmd
cl /EHsc /W4 /O2 main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake.exe
```

Or simply run:

```cmd
build.bat
```

## Compiler Flags Explained

| Flag | Purpose |
|------|---------|
| `/EHsc` | Enable C++ exception handling (synchronous). The `s` means standard C++ exceptions only; `c` means `extern "C"` functions never throw. Required for C++ code using standard library features. |
| `/W4` | Warning level 4 (high). Enables most useful warnings without being overly pedantic. Catches common mistakes like uninitialized variables, unreachable code, and type mismatches. |
| `/O2` | Optimize for speed. Enables inline expansion, intrinsic functions, and other optimizations. Produces faster code at the cost of longer compile times. |
| `/Fe:snake.exe` | Specifies the output executable name. Without this, the output would be `main.exe`. |

## Libraries Linked

| Library | Purpose |
|---------|---------|
| `user32.lib` | Windows User Interface API. Provides window creation (`CreateWindowEx`), message handling (`GetMessage`, `DispatchMessage`), input processing (`WM_KEYDOWN`), and timers (`SetTimer`). |
| `gdi32.lib` | Graphics Device Interface. Provides all rendering functions: device contexts (`CreateCompatibleDC`), bitmaps (`CreateCompatibleBitmap`), brushes (`CreateSolidBrush`), pens (`CreatePen`), text output (`TextOutW`), and drawing primitives (`FillRect`, `BitBlt`). |
| `winmm.lib` | Windows Multimedia API. Provides the `Beep()` function for audio feedback. Also includes `PlaySound()` if async audio is needed later. |

## Build Variants

### Debug Build
```cmd
cl /EHsc /W4 /Od /Zi main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake_debug.exe
```

| Flag | Purpose |
|------|---------|
| `/Od` | Disable optimizations for easier debugging |
| `/Zi` | Generate debug information (PDB file) |

### Release Build (Current)
```cmd
cl /EHsc /W4 /O2 main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake.exe
```

### Smaller Executable
```cmd
cl /EHsc /W4 /O1 /GS- main.cpp user32.lib gdi32.lib winmm.lib /Fe:snake_small.exe
```

| Flag | Purpose |
|------|---------|
| `/O1` | Optimize for size instead of speed |
| `/GS-` | Disable buffer security checks (smaller code, use with caution) |

## Output Files

After a successful build:

| File | Description |
|------|-------------|
| `snake.exe` | The compiled game executable |
| `main.obj` | Intermediate object file (can be deleted) |

## Troubleshooting

### "cl is not recognized"
Run from a Visual Studio Developer Command Prompt, or execute:
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
```

### Linker errors about unresolved symbols
Ensure all three libraries are specified: `user32.lib gdi32.lib winmm.lib`

### Warning C4005 (macro redefinition)
This was fixed by renaming color constants from `COLOR_*` to `CLR_*` to avoid conflicts with Windows SDK definitions.
