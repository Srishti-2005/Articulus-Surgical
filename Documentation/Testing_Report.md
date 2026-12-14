# Testing Report

## 1. Build Verification

All targets were compiled cleanly using `build_all.bat` (`MSVC 19.51` for x86, `/std:c++17 /W4 /WX`, zero warnings, zero errors):
- `bin\Problem1_CircleRasterization.exe` — Built successfully
- `bin\Problem2_BestFitCircle.exe` — Built successfully
- `bin\ExtraCredit_BestFitEllipse.exe` — Built successfully
- `bin\UnitTests.exe` — Built and executed (`32 passed, 0 failed`)

## 2. Automated C++ Unit Test Results (`Tests/UnitTests.cpp`)

Executed via `bin\UnitTests.exe` after the final source edits:

| Category | Test Case | Expected Result | Observed Output | Status |
|---|---|---|---|---|
| Grid & Mapping | GridModel 20x20 init | 400 gray/unselected points | `[PASS] GridModel initializes 20x20 = 400 points` | Pass |
| Grid & Mapping | Initial selection count | 0 selected points | `[PASS] GridModel starts with 0 selected points` | Pass |
| Grid & Mapping | Toggle on | Point (5,7) becomes selected | `[PASS] GridModel toggle selects point (5,7)` | Pass |
| Grid & Mapping | Toggle off | Point (5,7) returns unselected | `[PASS] GridModel second toggle deselects point (5,7)` | Pass |
| Grid & Mapping | Multiple selections | Tracks count accurately | `[PASS] GridModel tracks multiple selections` | Pass |
| Grid & Mapping | Clear selection | Resets count to 0 | `[PASS] GridModel clearSelection resets all points` | Pass |
| Grid & Mapping | Grid inside margins | Points `(0,0)` and `(19,19)` inside `[0, 600]` | `[PASS] CoordinateMapper keeps 20x20 grid within canvas margins` | Pass |
| Grid & Mapping | Un-snapped round-trip | Fractional `(9.37, 11.64)` preserved | `[PASS] CoordinateMapper preserves un-snapped floating-point coordinates` | Pass |
| Grid & Mapping | Hit-test near point | Selects `(0,0)` | `[PASS] CoordinateMapper hit-tests nearby grid point` | Pass |
| Grid & Mapping | Hit-test distant click | Margin click `(1,1)` rejected | `[PASS] CoordinateMapper rejects distant margin click` | Pass |
| Problem 1 | Medium un-snapped circle | Highlights circumference points | `[PASS] CircleRasterizer selects circumference points for medium circle` | Pass |
| Problem 1 | Inner/outer radii | `r_in <= d <= r_out` and `r_in <= R <= r_out` | `[PASS] CircleRasterizer inner/outer bounds enclose selected points and user circle` | Pass |
| Problem 1 | Sub-cell tiny circle | Highlights closest grid point(s) | `[PASS] CircleRasterizer handles tiny circle inside grid cell` | Pass |
| Problem 1 | Boundary-clipped circle | Highlights valid in-bounds points | `[PASS] CircleRasterizer handles circle clipped by grid boundaries` | Pass |
| Problem 1 | Zero-radius input | Safe no-op (`hasCircle == false`) | `[PASS] CircleRasterizer handles zero-radius safely` | Pass |
| Problem 1 | Off-grid empty circle | Safe empty result (`selectedCount == 0`) | `[PASS] CircleRasterizer handles empty off-grid selection safely` | Pass |
| Problem 2 | 0, 1, 2 points | Rejected with message | `[PASS] CircleFitter rejects 0/1/2 points` (3 checks) | Pass |
| Problem 2 | Repeated points | Rejected (`< 3` distinct) | `[PASS] CircleFitter rejects repeated points with <3 distinct locations` | Pass |
| Problem 2 | Horizontal collinear | Rejected safely | `[PASS] CircleFitter rejects horizontal collinear points` | Pass |
| Problem 2 | Diagonal collinear | Rejected safely | `[PASS] CircleFitter rejects diagonal collinear points` | Pass |
| Problem 2 | Exact 12-point circle | Center `(9,9)`, `R=5` within `1e-6` | `[PASS] CircleFitter recovers exact circle parameters on 12-point circle` | Pass |
| Problem 2 | Noisy grid arc | `RMS < 0.6` grid units | `[PASS] CircleFitter fits noisy grid arc with low RMS error` | Pass |
| Extra Credit | `< 5` points | Rejected safely | `[PASS] EllipseFitter rejects <5 points` | Pass |
| Extra Credit | Collinear 5 points | Rejected safely | `[PASS] EllipseFitter rejects collinear points` | Pass |
| Extra Credit | Parallel lines | Rejected (`4ac - b^2 == 0`) | `[PASS] EllipseFitter rejects parallel lines` | Pass |
| Extra Credit | Horizontal ellipse | Recovers center `(9.5, 9.5)`, `a=7, b=3, 0°` | `[PASS] EllipseFitter recovers horizontal ellipse` | Pass |
| Extra Credit | Vertical ellipse | Recovers center `(10, 8)`, `a=6.5, b=2.5, 90°` | `[PASS] EllipseFitter recovers vertical ellipse` | Pass |
| Extra Credit | Rotated 35° ellipse | Recovers center, axes, and `35°` angle | `[PASS] EllipseFitter recovers rotated 35-degree ellipse` | Pass |
| Extra Credit | Circular point set | Recovers `a == b == 5.0` | `[PASS] EllipseFitter recovers circular points cleanly` | Pass |
| Extra Credit | Quantized grid ellipse | `RMS < 0.6` grid units | `[PASS] EllipseFitter fits quantized grid ellipse points with low RMS error` | Pass |

**Total Automated Unit Tests:** 32 passed, 0 failed.

## 3. Interactive GUI Manual Verification Checklist

Note: The interactive OpenGL/GLUT windows require live desktop mouse/keyboard input and were compiled and linked cleanly (`bin\Problem1_CircleRasterization.exe`, `bin\Problem2_BestFitCircle.exe`, `bin\ExtraCredit_BestFitEllipse.exe`), while interactive visual checks should be verified directly on the Windows desktop:

| Application | Interaction to Verify | Expected Behavior |
|---|---|---|
| `Problem1_CircleRasterization.exe` | Startup | 20×20 evenly spaced gray points inside white window |
| `Problem1_CircleRasterization.exe` | Left click + drag | Un-snapped center fixed; live blue preview circle updates smoothly |
| `Problem1_CircleRasterization.exe` | Left mouse release | Preview replaced by blue highlighted points, thick blue original circle, and two thin red concentric inner/outer circles |
| `Problem1_CircleRasterization.exe` | Second click + drag | Previous grid points & circles reset cleanly before new drag |
| `Problem2_BestFitCircle.exe` | Left click on points | Toggles clicked points between gray and blue; margin clicks ignored |
| `Problem2_BestFitCircle.exe` | Press `G` (valid / invalid) | Draws red best-fit circle or displays error message in status bar |
| `Problem2_BestFitCircle.exe` | Press `C` | Resets all 400 points to gray and clears fitted circle |
| `ExtraCredit_BestFitEllipse.exe` | Select `>= 5` points + press `G` | Draws rotated red best-fit ellipse; `C` resets cleanly |
