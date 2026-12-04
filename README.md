# GRAPHICS LAB

**Interactive Computer Graphics Laboratory**

An educational desktop application built with C++17 and Qt 6 Widgets to demonstrate core computer graphics algorithms step by step, connecting mathematical formulas, decision parameters, computed coordinates, and rasterized/transformed output.

## Current Baseline (WP-0 + WP-1)

- CMake + C++17 + Qt 6 Widgets foundation
- Main application shell with navigation sidebar, header, Dashboard, and module placeholders:
  - Dashboard
  - Rasterization Lab
  - Transformations Lab
  - Clipping Lab
  - Learning & Analysis
- Translation-ready UI strings via Qt `tr()` and RTL/LTR-compatible layouts
- Optional Qt Test smoke suite (`tst_smoke`)

## Prerequisites

- C++17 compiler (e.g., MinGW-w64 GCC matching your Qt kit)
- Qt 6 (Widgets; Test optional for `tst_smoke`)
- CMake 3.20+
- Ninja (recommended)

## Build & Test Commands

Ensure your matching compiler, Qt `bin`, CMake, and Ninja are available on `PATH`, and pass `-DCMAKE_PREFIX_PATH=<path-to-qt-kit>` if Qt is not already discoverable.

### Configure & Build (Debug)

```powershell
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<QT_KIT_PATH>
cmake --build build/debug
```

### Configure & Build (Release)

```powershell
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<QT_KIT_PATH>
cmake --build build/release
```

### Run Smoke Test

```powershell
ctest --test-dir build/debug --output-on-failure
```

### Run Application

```powershell
.\build\debug\graphics_lab.exe
```

## Project Documentation

See `GRAPHICS_LAB_Implementation_Plan_v1.0.pdf` in the repository root for the full technical and functional specification.
