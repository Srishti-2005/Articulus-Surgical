# Algorithm Explanation & Architecture Analysis

## 1. Software Architecture & Separation of Spaces

The starter framework provided `Canvas` (OpenGL/GLUT window setup, point/circle drawing, mouse button, and keyboard callbacks), but omitted mouse-drag motion callbacks. `Common/Canvas.h` and `Common/Canvas.cpp` extend the framework with:
- `virtual void onMouseMotion(int x, int y)` registered via `glutMotionFunc`.
- `virtual void onResize(GLuint width, GLuint height)` invoked from `Canvas::reshape`.
- `drawCircleF(...)` and `drawEllipseF(...)` using floating-point coordinates and `glPushAttrib(GL_LINE_BIT)` / `glLineWidth(...)` so thick and thin pens do not leak state across draw calls.

To maintain strict separation between **canvas pixel space** and **logical 20 × 20 grid space**:
- `GridModel` (`Common/GridModel.*`) stores only logical indices `(row, col)` in `[0, 19] × [0, 19]` and selection flags.
- `CoordinateMapper` (`Common/CoordinateMapper.*`) performs bidirectional affine mapping with uniform isotropic spacing:
  $$\text{spacing} = \min\left(\frac{W - 2m}{\text{cols}-1}, \frac{H - 2m}{\text{rows}-1}\right)$$
  Uniform spacing guarantees that a circle in pixel space maps to an exact circle in logical grid space even when the window is non-square.

---

## 2. Problem 1 — Circle Rasterization (`CircleRasterizer`)

### 2.1 Un-snapped Circle Capture
On `GLUT_DOWN`, the pixel position is converted continuously via `CoordinateMapper::canvasToGrid` without rounding, preserving sub-grid centers $(c_x, c_y) \in \mathbb{R}^2$. During `onMouseMotion`, the live radius in grid units is $R = \sqrt{(x - c_x)^2 + (y - c_y)^2}$.

### 2.2 Nearest-Neighbor Grid Point Selection
A naive radial band $|d - R| \le \tau$ has a fundamental geometric flaw on a square lattice:
- If $\tau < \frac{\sqrt{2}}{2} \approx 0.707$, diagonal ($45^\circ$) arcs leave gaps where the circle passes between grid nodes.
- If $\tau \ge 0.707$, axis-aligned ($0^\circ, 90^\circ$) arcs select redundant 2–3-point-thick clusters.

To produce a crisp, single-point-wide, 8-connected representation for arbitrary continuous $(c_x, c_y, R)$:
1. **Horizontal Grid Line Crossings ($y = \text{row}$)**: For each grid row within $|y - c_y| \le R$, compute intersections $x_{\pm} = c_x \pm \sqrt{R^2 - (y - c_y)^2}$. In steep octants ($|\Delta x| \ge |\Delta y| - 0.5$), round $x_{\pm}$ to the nearest valid column index.
2. **Vertical Grid Line Crossings ($x = \text{col}$)**: Symmetrically, for each grid column within $|x - c_x| \le R$, compute $y_{\pm} = c_y \pm \sqrt{R^2 - (x - c_x)^2}$. In shallow octants ($|\Delta y| \ge |\Delta x| - 0.5$), round $y_{\pm}$ to the nearest valid row index.
   The $0.5$-unit octant overlap margin ensures points lying directly on the $45^\circ$ diagonal are never skipped between the two passes.
3. **Sub-Cell Fallback**: If a very small circle lies strictly inside a unit grid square without intersecting any grid line (0 crossings selected), `CircleRasterizer` selects the grid point(s) minimizing $|d - R|$ provided the minimum error is within $0.75$ grid units (handling small circles inside the grid while keeping off-grid circles safely empty).

### 2.3 Inner and Outer Bounding Circles
Given the non-empty highlighted point set $S = \{P_1, \dots, P_k\}$ and exact center $C = (c_x, c_y)$:
$$r_{\text{inner}} = \min_{P_i \in S} \|P_i - C\|_2, \qquad r_{\text{outer}} = \max_{P_i \in S} \|P_i - C\|_2$$
Both circles are concentric with the user's un-snapped center $C$ and drawn with thin red lines (`1.1 px`), while the original user circle is drawn in thick blue (`3.2 px`).

---

## 3. Problem 2 — Best-Fit Circle (`CircleFitter`)

### 3.1 Input Validation & Conditioning
- Rejects `< 3` total points or `< 3` distinct points (using pairwise distance tolerance $10^{-9}$).
- Shifts coordinates by the centroid $(\bar{x}, \bar{y})$ to $(u_i, v_i) = (x_i - \bar{x}, y_i - \bar{y})$ to reduce floating-point cancellation in cubic/quartic sums.
- Checks the $2 \times 2$ covariance determinant $\det(\Sigma) = (\sum u_i^2)(\sum v_i^2) - (\sum u_i v_i)^2$ relative to $(\text{trace}(\Sigma))^2$ to reject collinear point sets before solving.

### 3.2 Stage 1: Algebraic Least-Squares Initialization (Kåsa)
Expanding $(u - a)^2 + (v - b)^2 = r^2$ gives the linear-in-parameters form:
$$u^2 + v^2 + A u + B v + C = 0$$
Minimizing $\sum_i (u_i^2 + v_i^2 + A u_i + B v_i + C)^2$ yields a $3 \times 3$ symmetric normal-equation system solved using `Articulus::solveLinearSystem` (Gaussian elimination with partial pivoting and relative pivot singularity checks). Center and radius follow from:
$$a = -\frac{A}{2}, \qquad b = -\frac{B}{2}, \qquad r = \sqrt{\frac{A^2 + B^2}{4} - C}$$

### 3.3 Stage 2: Damped Gauss-Newton (Levenberg–Marquardt) Refinement
Algebraic fitting weights residuals approximately by $2r(d_i - r)$, which biases partial arcs slightly toward smaller radii. Starting from the Kåsa estimate, `CircleFitter` performs up to 20 damped Gauss-Newton iterations minimizing the true orthogonal geometric objective:
$$E(a, b, r) = \sum_{i=1}^{N} \left(\sqrt{(u_i - a)^2 + (v_i - b)^2} - r\right)^2$$
with Jacobian row $J_i = \begin{bmatrix} -\frac{u_i - a}{d_i} & -\frac{v_i - b}{d_i} & -1 \end{bmatrix}$. Steps are accepted only when $E$ decreases and $r > 0$. Finally, extreme radii ($r > 10^4 \times \text{span}$) are rejected as numerically unstable near-collinear fits.

---

## 4. Extra Credit — Best-Fit Ellipse (`EllipseFitter`)

### 4.1 Constrained Conic Formulation (Halíř & Flusser, 1998)
A general 2D conic is $a x^2 + b xy + c y^2 + d x + e y + f = 0$, which represents a real ellipse only when $4ac - b^2 > 0$.

1. **Normalization**: Points are centered at $(\bar{x}, \bar{y})$ and isotropically scaled by their RMS radius $s$ to $(u_i, v_i)$. Isotropic scaling preserves circularity and rotation angles while keeping fourth-order scatter entries near $O(1)$.
2. **Block Scatter Decomposition**: Split the design matrix $D = [D_1 \mid D_2]$ with $D_{1,i} = [u_i^2, u_i v_i, v_i^2]$ and $D_{2,i} = [u_i, v_i, 1]$. Accumulate $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$.
3. **Schur Complement Reduction**: Verify non-collinearity via $S_3$, invert $S_3$ via `solveLinearSystem`, form $T = -S_3^{-1} S_2^T$, and construct the $3 \times 3$ symmetric reduced scatter matrix $M = S_1 + S_2 T$.
4. **Constrained Eigensolution (`jacobiEigenSymmetric3x3`)**:
   Diagonalize $M = V \operatorname{diag}(\lambda_0, \lambda_1, \lambda_2) V^T$:
   - **Rank-deficient / exact case** (1 near-zero eigenvalue, e.g. $N=5$ points or noiseless circles/ellipses): verify whether the nullvector satisfies $4ac - b^2 > 0$; reject parabolas/hyperbolas or parallel lines.
   - **Full-rank noisy case**: whiten $W = V D^{-1/2}$, form symmetric $K = W^T C_1 W$ where $C_1 = \begin{bmatrix} 0 & 0 & 2 \\ 0 & -1 & 0 \\ 2 & 0 & 0 \end{bmatrix}$, diagonalize $K$, and choose the eigenvector with largest positive eigenvalue ($\mathbf{a}_1 = W \mathbf{y}$), guaranteeing $4ac - b^2 > 0$.
5. **Geometric Parameter Extraction**:
   Recover $[d, e, f]^T = T \mathbf{a}_1$, solve for center $(u_c, v_c)$, evaluate constant offset $f_c$ at center (requiring $-f_c > 0$), and diagonalize $\begin{bmatrix} a & b/2 \\ b/2 & c \end{bmatrix}$ to obtain semi-major axis $r_{\text{major}}$, semi-minor axis $r_{\text{minor}}$, and major-axis rotation angle $\phi$, then un-scale back to original coordinates.

---

## 5. Complexity Summary

| Operation | Time Complexity | Space Complexity |
|---|---|---|
| Initialize / render 20 × 20 grid | $O(R \cdot C) = O(400)$ | $O(400)$ |
| Nearest grid point click hit-test (`CoordinateMapper`) | $O(1)$ | $O(1)$ |
| Circle rasterization (`CircleRasterizer`) | $O(R + C) = O(40)$ (fallback $O(400)$) | $O(400)$ |
| Inner & outer bounding radii | $O(k)$ ($k$ selected points) | $O(k)$ |
| Best-fit circle (`CircleFitter`) | $O(N)$ per LM step ($\le 20$ steps) | $O(N)$ |
| Best-fit ellipse (`EllipseFitter`) | $O(N)$ scatter + $O(1)$ $3\times 3$ Jacobi | $O(1)$ matrices |
