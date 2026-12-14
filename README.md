# Articulus Surgical — Software Engineer (C++) Assignment

Modular C++17 / OpenGL / GLUT implementation of **Problem 1 (Circle Rasterization)**, **Problem 2 (Best-Fit Circle)**, and **Extra Credit (Best-Fit Ellipse)** with zero external math/fitting libraries.

- **Interactive Web Demo (GitHub Pages)**: https://srishti-2005.github.io/Articulus-Surgical/
- **Repository**: https://github.com/Srishti-2005/Articulus-Surgical

## Project Structure

```text
Articulus Surgical/
├── Articulus_Cpp_Assignment.sln        # Visual Studio solution (3 Win32 projects)
├── build_all.bat                       # One-command MSVC x86 build + unit test script
├── README.md
├── Common/                             # Shared framework, grid model, coordinate mapping, math
│   ├── Canvas.h / Canvas.cpp           # Extended GLUT canvas (motion, resize, float circle/ellipse)
│   ├── GridCanvas.h / GridCanvas.cpp   # Shared 20x20 grid rendering & status HUD base class
│   ├── GridModel.h / GridModel.cpp     # Logical 20x20 grid state (rows x cols, selection flags)
│   ├── CoordinateMapper.h / .cpp       # Bidirectional grid <-> canvas pixel coordinate mapper
│   ├── GeometryUtils.h / .cpp          # Linear solver (partial pivoting), 3x3 Jacobi eigensolver
│   └── glut.h, glut32.lib, glut32.dll  # Provided 32-bit GLUT dependency
├── Problem1_CircleRasterization/       # Problem 1 executable project
│   ├── CircleRasterizer.h / .cpp
│   ├── MyCanvas.h / .cpp
│   ├── main.cpp
│   └── Problem1_CircleRasterization.vcxproj (.filters)
├── Problem2_BestFitCircle/             # Problem 2 executable project
│   ├── CircleFitter.h / .cpp
│   ├── MyCanvas.h / .cpp
│   ├── main.cpp
│   └── Problem2_BestFitCircle.vcxproj (.filters)
├── ExtraCredit_BestFitEllipse/         # Extra Credit executable project
│   ├── EllipseFitter.h / .cpp
│   ├── MyCanvas.h / .cpp
│   ├── main.cpp
│   └── ExtraCredit_BestFitEllipse.vcxproj (.filters)
├── Tests/
│   └── UnitTests.cpp                   # Automated C++ unit test suite (32 test cases)
├── Documentation/
│   ├── Algorithm_Explanation.md        # Mathematical derivations and design decisions
│   └── Testing_Report.md               # Automated test results & GUI verification checklist
└── Starter_Original/                   # Untouched backup of company-provided starter files
```

## Development Environment & Dependencies

- **Platform**: Windows (Win32 / x86 architecture matching the provided `glut32.lib` and `glut32.dll`)
- **Compiler**: MSVC (`cl.exe` 19.51 for x86, C++17, `/W4 /WX`)
- **Libraries**: Standard C++17, Windows OpenGL (`opengl32.lib`, `glu32.lib`), and provided GLUT (`Common\glut.h`, `Common\glut32.lib`, `Common\glut32.dll`). No third-party math or graphics libraries are used.

## Build & Run Instructions

### Option A: Command-Line Build Script (Recommended)

From the workspace root, run:

```bat
build_all.bat
```

This initializes the 32-bit MSVC environment (`vcvars32.bat`), compiles all three GLUT applications and `UnitTests.exe` with `/W4 /WX /std:c++17`, copies `Common\glut32.dll` into `bin\`, and executes `bin\UnitTests.exe`.

Run each application from `bin\`:

```bat
bin\Problem1_CircleRasterization.exe
bin\Problem2_BestFitCircle.exe
bin\ExtraCredit_BestFitEllipse.exe
```

### Option B: Visual Studio IDE

1. Open `Articulus_Cpp_Assignment.sln` in Visual Studio.
2. Select **Debug | Win32** or **Release | Win32** (must stay `Win32` to match `Common\glut32.lib`).
3. If prompted for platform toolset retargeting (configured for `v145`), select your installed MSVC toolset.
4. Build the solution; a post-build event copies `Common\glut32.dll` next to each `.exe`.

## Controls

### Problem 1 — Circle Rasterization (`Problem1_CircleRasterization.exe`)
- **Left Mouse Down + Drag**: Sets the exact (un-snapped) circle center and previews the live radius.
- **Left Mouse Release**: Erases the preview, highlights the nearest representing grid points in **blue**, draws the original circle in **thick blue**, and draws concentric **inner** and **outer** bounding circles in **thin red**.
- **New Left Mouse Down + Drag**: Resets the grid and previous circles to draw a new circle.
- **C**: Manually clears the grid.
- **ESC**: Exit.

### Problem 2 — Best-Fit Circle (`Problem2_BestFitCircle.exe`)
- **Left Mouse Click** on a grid point: Toggles the point between **gray** (unselected) and **blue** (selected).
- **G**: Computes and draws the least-squares best-fit circle (`>= 3` non-collinear points required).
- **C**: Resets all 400 grid points to gray and removes the fitted circle.
- **ESC**: Exit.

### Extra Credit — Best-Fit Ellipse (`ExtraCredit_BestFitEllipse.exe`)
- **Left Mouse Click** on a grid point: Toggles the point between **gray** and **blue**.
- **G**: Computes and draws the constrained direct least-squares best-fit rotated ellipse (`>= 5` non-collinear points required).
- **C**: Resets all 400 grid points to gray and removes the fitted ellipse.
- **ESC**: Exit.

## Algorithm Summary

- **Problem 1 (`CircleRasterizer`)**: Separates canvas pixel space from continuous logical grid space `[0, 19] x [0, 19]`, then uses octant-partitioned horizontal/vertical grid-line crossing selection (`|dx| >= |dy| - 0.5` and `|dy| >= |dx| - 0.5`) with a minimum-radial-error fallback for sub-cell circles. Inner/outer bounding radii are the minimum and maximum Euclidean distances from the un-snapped center to the selected points.
- **Problem 2 (`CircleFitter`)**: Centroid-shifted Kåsa algebraic least-squares solved via Gaussian elimination with partial pivoting, followed by damped Gauss-Newton (Levenberg-Marquardt) refinement over true Euclidean radial residuals.
- **Extra Credit (`EllipseFitter`)**: Isotropically normalized Halíř–Flusser (1998) direct least-squares ellipse fitting enforcing $4ac - b^2 > 0$, using a custom 3x3 cyclic Jacobi symmetric eigensolver to handle both exact/rank-deficient conics (e.g., 5 points or noiseless circles) and noisy point clouds.
