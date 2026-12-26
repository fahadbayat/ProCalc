# ProCalc

ProCalc is a cross-platform C++20 and Qt6 Widgets desktop calculator combining six engineering and mathematics modes in a unified dark theme.

## Modes

- **Scientific** — Expression evaluator with operator precedence, implicit multiplication (`2(3+4)`), `DEG`/`RAD` angle modes, trig, inverse trig, hyperbolic, log, power, and factorial functions, custom variables (`x = 12`), `ans`, history, and keyboard navigation (`Up`/`Down`/`Esc`).
- **Programmer** — Multi-base integer workspace (`HEX`, `DEC`, `OCT`, `BIN`) with selectable word sizes (`64`, `32`, `16`, `8`-bit), signed/unsigned display, bitwise operations, and interactive bit toggling.
- **Matrix** — Interactive `1x1` to `6x6` matrices (`A` and `B`) supporting `A + B`, `A - B`, `A * B`, `k * A`, `A^n` (including negative exponents), `A^T` / `B^T`, `det(A)`, `trace(A)`, `rank(A)`, `inv(A)`, and linear system solving (`Solve Ax = B`), with `Result -> A`, `Swap`, `Copy`, and history.
- **Complex** — Full complex arithmetic using `i` or `j`, polar input (`r@theta`), simultaneous `RECT`, `POLAR`, `EXP`, `RE`, and `IM` readouts, complex trig/log/sqrt/conjugate functions, variables, and `DEG`/`RAD` switching.
- **Graph** — Interactive 2D function plotter built with `QPainter` (no external charting libraries) for up to 4 simultaneous curves with pan, zoom-to-cursor, double-click reset, smart `Trace`, discontinuity handling (`tan(x)`, `1/x`), value table generation, presets, and PNG export.
- **Units** — Engineering unit converter across 14 categories (`Length`, `Mass`, `Temperature`, `Time`, `Area`, `Volume`, `Speed`, `Pressure`, `Energy`, `Power`, `Data` SI & binary, `Angle`, `Force`, `Frequency`) with math expression input, live all-units table, adjustable precision, and conversion history.

## Keyboard Shortcuts & Session Persistence

| Shortcut | Action |
| :--- | :--- |
| `Ctrl+1` – `Ctrl+6` | Switch between Scientific, Programmer, Matrix, Complex, Graph, and Units modes |
| `F1` | Open the About dialog |
| `Up` / `Down` | Navigate expression history (Scientific & Complex modes) |
| `Esc` | Clear the active input field (Scientific & Complex modes) |

Window geometry, last active mode, and Scientific angle mode (`DEG`/`RAD`) are saved automatically via `QSettings` and restored on the next launch.

## Project Structure

```text
procalc/
  core/
    Engine.hpp / Engine.cpp
    ProgrammerEngine.hpp / ProgrammerEngine.cpp
    MatrixEngine.hpp / MatrixEngine.cpp
    ComplexEngine.hpp / ComplexEngine.cpp
    UnitConverter.hpp / UnitConverter.cpp
  ui/
    main.cpp
    MainWindow.hpp / MainWindow.cpp
    ProgrammerWidget.hpp / ProgrammerWidget.cpp
    MatrixWidget.hpp / MatrixWidget.cpp
    ComplexWidget.hpp / ComplexWidget.cpp
    GraphWidget.hpp / GraphWidget.cpp
    UnitConverterWidget.hpp / UnitConverterWidget.cpp
  tests/
    test_engines.cpp
  .github/workflows/
    ci.yml
  CMakeLists.txt
  README.md
```

## Requirements

- **CMake** `3.16` or newer
- **C++20 compiler** (MSVC 2022, GCC, or Clang)
- **Qt6 (`Widgets`)** — required only for the desktop GUI (optional for headless unit tests)

## Build & Run

### GUI + Unit Tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Headless Unit Tests Only (no Qt required)

```bash
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DPROCALC_BUILD_GUI=OFF -DPROCALC_BUILD_TESTS=ON
cmake --build build-tests --config Release
ctest --test-dir build-tests -C Release --output-on-failure
```

## Release Milestones

| Version | Highlights |
| :--- | :--- |
| `v0.5.0` | Matrix & Linear Algebra Mode |
| `v0.6.0` | Complex Numbers Mode |
| `v0.7.0` | Interactive 2D Graphing Mode |
| `v0.8.0` | Engineering Unit Converter (14 categories) |
| `v0.9.0` | `procalc_core` library split, CTest unit tests, README, and GitHub Actions CI |
| `v1.0.0` | Full 5-engine test suite, `QSettings` persistence, unified shortcuts, About dialog, and automated GitHub Releases |