# GRAPHICS LAB

**Interactive Computer Graphics Laboratory** (v0.1.0)

GRAPHICS LAB is an educational C++17 / Qt 6 Widgets desktop application designed to visualize and explain foundational 2D computer graphics algorithms step by step. Rather than treating scan conversion, matrix transformations, and clipping as black-box drawing calls, each laboratory connects mathematical formulas, decision parameters, coordinate tables, and live geometric rendering in one synchronized workspace.

---

## Implemented Laboratories & Features

### 1. Rasterization Lab
- **Line Drawing:** DDA, Bresenham Line
- **Circle Drawing:** Direct Cartesian, Polar, Incremental Polar, Midpoint, Bresenham Circle
- **Ellipse Drawing:** Direct Cartesian, Parametric, Polar, Midpoint Ellipse (Region 1 and Region 2)
- Editable coordinates/radii/step angle, built-in presets, active-pixel highlighting, decision-parameter formulas, and step calculation tables.

### 2. Transformations Lab
- **2D Homogeneous Matrix Operations (`3×3`):** Translation, Scaling, Rotation (origin and arbitrary pivot), Reflection (`X-axis`, `Y-axis`, `Origin`, `y = x`), and Horizontal/Vertical Shearing.
- Editable polygon vertices (`Triangle`, `Rectangle`, `Custom`), operation queue builder (`Add`, `Up`, `Down`, `Remove`), live `Applied M_k` and `Composite M_total` matrix panels, and column-vector coordinate tables.

### 3. Clipping & Viewing Lab
- **Point Clipping:** Point-in-window boundary classification.
- **Line Clipping:** Cohen–Sutherland (4-bit outcodes) and Liang–Barsky (parametric `tEnter` / `tLeave`).
- **Polygon Clipping:** Sutherland–Hodgman edge-by-edge clipping against Left, Right, Bottom, and Top boundaries.
- **Window-to-Viewport Mapping:** Analytical world-window to viewport transformation with scaling/translation matrix display.

### 4. Educational, Playback & Localization Features
- **Synchronized PlaybackBar:** `Restart`, `Previous`, `Play` / `Pause`, `Next`, and `Speed` (`1x`, `2x`, `4x`) controls, plus clickable rows in step calculation tables.
- **Learning & Analysis:** Built-in `Quick Start`, `Algorithm Reference`, and `About` sections.
- **Bilingual Runtime Localization (English / Persian):** Instant runtime switching between `English` (LTR) and `Persian (فارسی)` (RTL) persisted via `QSettings`, with embedded Qt translation resources (`:/i18n/graphics_lab_fa_IR.qm`) and bidi isolation so mathematical formulas, matrices, and coordinates remain LTR.

---

## Technologies

- **Language Standard:** C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`)
- **UI & i18n Framework:** Qt 6 Widgets + Qt 6 LinguistTools (verified with Qt 6.11.2 MinGW 64-bit)
- **Test Framework:** Qt 6 Test + CTest (`tst_smoke`, 44 smoke tests; excluded from the Release application binary)
- **Build System:** CMake 3.20+ (verified with CMake 3.30.5) and Ninja (verified with Ninja 1.12.1)
- **Compiler Toolchain:** MinGW-w64 `g++` 13.1.0 (`x86_64-posix-seh-rev1`)

---

## Prerequisites: End-User vs. Developer

- **End Users (Portable Windows Release):**
  - 64-bit Windows (`x64`) only. No Qt SDK, MinGW, CMake, or IDE installation is required when running the standalone release package.
- **Developers (Building from Source):**
  - Qt 6.11.2 (`mingw_64` kit, including `Widgets`, `LinguistTools`, and `Test`)
  - MinGW-w64 GCC 13.1.0 (`C:\Qt\Tools\mingw1310_64\bin`)
  - CMake 3.20+ (`C:\Qt\Tools\CMake_64\bin`)
  - Ninja (`C:\Qt\Tools\Ninja`)

---

## Developer Build & Test (PowerShell)

Ensure the Qt MinGW 13.1.0 toolchain takes precedence in `PATH` before any other MinGW/MSYS2 installation:

```powershell
$env:PATH = "C:\Qt\6.11.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:PATH"
```

### Configure & Build (Debug)

```powershell
cmake -S . -B build/debug -G Ninja `
    -DCMAKE_BUILD_TYPE=Debug `
    -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 `
    -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
    -DBUILD_TESTING=ON
cmake --build build/debug
ctest --test-dir build/debug --output-on-failure
```

### Configure & Build (Clean Release)

```powershell
cmake -S . -B build/final-release -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64 `
    -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
    -DBUILD_TESTING=ON
cmake --build build/final-release
ctest --test-dir build/final-release --output-on-failure
```

### Run Locally (Development)

```powershell
.\build\final-release\graphics_lab.exe
```

---

## Standalone Windows Release

The portable Windows x64 delivery package is assembled outside the repository at:

- **Deployment folder:** `..\GRAPHICS_LAB_Delivery\GRAPHICS_LAB_Release\`
- **Portable ZIP archive:** `..\GRAPHICS_LAB_Delivery\GRAPHICS_LAB_Windows_Release_0.1.0.zip`

To run the packaged application on Windows x64:
1. Extract the entire `GRAPHICS_LAB_Windows_Release_0.1.0.zip` archive to a folder.
2. Keep `graphics_lab.exe` together with all DLLs and plugin directories (`platforms\qwindows.dll`, `styles\`, `imageformats\`, etc.).
3. Double-click `graphics_lab.exe`.

---

## Documentation

- [User Guide (English & فارسی)](docs/USER_GUIDE.md)
- [University Presentation Guide (فارسی)](docs/PRESENTATION_GUIDE_FA.md)
- [Release Manifest & Verification Report](docs/RELEASE_MANIFEST.md)
- [Implementation Plan v1.0](GRAPHICS_LAB_Implementation_Plan_v1.0.pdf)
