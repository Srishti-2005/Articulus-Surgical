# Screen Recording & Voiceover Script — Articulus Surgical C++ Assignment

**Target Duration:** ~2 minutes  
**Resolution:** 1280×720 or 1920×1080 (white canvas clearly visible)  
**Pre-built Video:** A synthesized walkthrough video generated directly from the C++ algorithms is also included at `Documentation/Articulus_Demo.mp4` (built via `record_demo.ps1 -Mode Synthesize`).

---

## Scene-by-Scene Script

### 1. Introduction & Build Verification (0:00 – 0:20)
- **Action:** Show the project folder (`Articulus_Cpp_Assignment.sln`, `Common/`, `Problem1_CircleRasterization/`, `Problem2_BestFitCircle/`, `ExtraCredit_BestFitEllipse/`) and run `build_all.bat` in a terminal.
- **Narration:**
  > "Hello, this is a demonstration of my Articulus Surgical Software Engineer C++ assignment. The solution separates shared grid modeling, coordinate mapping, and linear algebra in `Common/` from three standalone GLUT/OpenGL projects: Problem 1, Problem 2, and the Extra Credit Best-Fit Ellipse. Running `build_all.bat` compiles all executables cleanly under `/W4 /WX` with zero third-party libraries and passes all 32 unit tests."

### 2. Problem 1 — Circle Rasterization (0:20 – 0:55)
- **Action:** Launch `bin\Problem1_CircleRasterization.exe`.
  1. Pause briefly on the initial 20×20 gray point grid.
  2. Left-click between grid points (un-snapped center) and drag outward smoothly to show the live preview circle.
  3. Release the left mouse button to display the blue rasterized grid points, the thick blue user circle, and the thin red inner and outer bounding circles.
  4. Click and drag at a second location (including near a grid edge) to show automatic reset and boundary handling.
- **Narration:**
  > "In Problem 1, the 20×20 grid initializes in gray. Clicking and dragging sets an exact, un-snapped floating-point center in logical grid space and previews the radius in real time via the `glutMotionFunc` extension. Releasing the mouse highlights the nearest circumference points in blue using octant-partitioned horizontal and vertical grid-line crossings so diagonal arcs remain 8-connected without gaps or thick bands. The original circle renders in thick blue, and the concentric inner and outer bounding circles—computed from the minimum and maximum distances of the selected points—render in thin red. Starting a new drag automatically resets the grid."

### 3. Problem 2 — Best-Fit Circle (0:55 – 1:30)
- **Action:** Press `ESC` to close Problem 1 and launch `bin\Problem2_BestFitCircle.exe`.
  1. Click 3 collinear points along one row and press `G` to demonstrate graceful rejection (`Collinear or degenerate points` error message).
  2. Press `C` to clear the grid back to gray.
  3. Click 7 points forming a curved arc and press `G` to compute and render the red best-fit circle.
  4. Press `C` to reset the grid.
- **Narration:**
  > "In Problem 2, clicking points toggles them between gray and blue, while margin clicks outside the hit threshold are ignored. Pressing `G` on fewer than 3 or collinear points safely rejects the degenerate configuration. Selecting a curved set of points and pressing `G` computes a centroid-shifted Kåsa algebraic fit refined by damped Gauss-Newton Levenberg–Marquardt minimization over orthogonal radial distances. Pressing `C` resets all 400 points."

### 4. Extra Credit — Best-Fit Ellipse (1:30 – 2:00)
- **Action:** Press `ESC` and launch `bin\ExtraCredit_BestFitEllipse.exe`.
  1. Select 10–12 points arranged along a tilted ellipse and press `G` to display the rotated red best-fit ellipse with its center, semi-axes, and angle in the status bar.
  2. Press `C` to clear, select points along a horizontal or vertical ellipse, and press `G` again, then press `ESC` to exit.
- **Narration:**
  > "For the Extra Credit task, Problem 2 is extended with the Halíř–Flusser direct least-squares ellipse fitter. Points are isotropically normalized, and a custom 3×3 cyclic Jacobi symmetric eigensolver enforces the $4ac - b^2 > 0$ ellipse constraint without external libraries. This recovers arbitrary rotated, horizontal, vertical, and circular ellipses cleanly. Thank you for watching."
