# Integrating BKPLift with MIP solvers

BKPLift is a **library**, not a solver plugin. Call it from a **user-cut callback** or a **custom separator** when you have:

- a **0-1** knapsack row `sum_j a_{ij} x_j <= b_i`,
- the fractional LP solution `x*` at the current node.

The library returns a lifted cover inequality `sum_j alpha_j x_j <= beta` as coefficients in `coef[]` and rhs in `rhs`.

Lifting is applied **independently to each knapsack constraint** (see [ALGORITHM.md](ALGORITHM.md)).

## Scope

| BKPLift supports | Use [DLLifting](https://github.com/wangxintong216-Cinty/dllifting) instead |
|------------------|-------------------------------------------------------------------------------|
| Binary variables `x_j in {0,1}` | General upper bounds `u_j > 1` |
| Knapsack rows `sum a_{ij} x_j <= b_i` | `>=` knapsack rows |
| Kaparis-Lopes seed + three-phase lifting | DL/DP hybrid switching |

## Data mapping

| BKPLift | Typical MIP meaning |
|---------|---------------------|
| `weight[j]` | Knapsack coefficient `a_{ij}` (non-negative) |
| `x[j]` | Fractional LP value `x_j^*` at the current node |
| `coef[j]` | Output cut coefficient `alpha_j` |
| `rhs` | Output cut rhs `beta` |
| `capacity` | Knapsack rhs `b_i` |
| `is_at_ub[j]` | `1` = down-lift (variable in `C ∩ N^1`); `0` = up-lift |
| `seed[]` | Indices in the seed cover `C \ N^1` |
| `lifting_order[]` | Sequential lifting order (Kaparis & Lopes, 2008) |

Cuts are always emitted as **`sum_j coef[j] * x_j <= rhs`**.

## Recommended: one-call separation (C++)

When the row is 0-1 and you only need the standard Kaparis-Lopes pipeline:

```cpp
#include <BKPLift.h>

bool try_add_cover_cut(/* solver handles */, const double* weight,
                       const double* x, int n, int capacity) {
  std::vector<double> coef(n, 0.0);
  double rhs = 0.0;

  if (bkplift_separate(weight, x, n, capacity, coef.data(), &rhs) != BKPLIFT_OK)
    return false;

  // Optional: check violation at x*
  double lhs = 0.0;
  for (int j = 0; j < n; ++j)
    lhs += coef[j] * x[j];
  if (lhs <= rhs + BKPLIFT_EPS)
    return false;

  // solver->addCut(n, indices, coef, '<=', rhs);
  return true;
}
```

## Two-step: seed + lift (C++)

Use this when you already have a custom cover finder or want to inspect the seed:

```cpp
#include <BKPLift.h>
#include <BKPLiftSeed.h>

void add_lifted_cover_cut(const double* weight, const double* x, int n, int capacity) {
  std::vector<double> coef(n, 0.0);
  std::vector<int> is_at_ub(n, 0);
  std::vector<int> seed(n), order(n);
  int n_seed = 0, n_order = 0;

  if (!bkplift_seed::kaparisSeedAndOrder(
          n, weight, x, coef.data(), is_at_ub.data(),
          seed.data(), n_seed, order.data(), n_order, capacity))
    return;

  double rhs = 0.0;
  BKPLift ctx;
  if (bkplift_lift(&ctx, coef.data(), weight, is_at_ub.data(),
                   capacity, 0, seed.data(), n_seed,
                   order.data(), n_order, &rhs, n) != BKPLIFT_OK)
    return;

  // solver->addCut(n, indices, coef.data(), '<=', rhs);
}
```

## C API (solver callbacks)

The C ABI is suitable for CPLEX, Gurobi, and other C-style callbacks:

```c
#include <bkplift_c.h>

int separate_and_add(int n, const double* weight, const double* x, int capacity) {
  double* coef = calloc((size_t)n, sizeof(double));
  double rhs = 0.0;
  int rc = bkplift_separate_cut(n, weight, x, capacity, coef, &rhs);
  if (rc != BKPLIFT_C_OK) {
    free(coef);
    return 0;
  }
  /* add cut: sum coef[j]*x_j <= rhs */
  free(coef);
  return 1;
}
```

To lift a pre-built seed:

```c
double rhs = 0.0;
int rc = bkplift_lift_cover(n, coef, weight, is_at_ub,
    capacity, 0, seed, n_seed, lifting_order, n_order, &rhs);
```

## IBM CPLEX

Use a **user cut** callback (`CPXsetusercutcallbackfunc`) or **lazy constraint** callback when separating at fractional nodes.

1. In the callback, read the fractional solution `x` (`CPXgetx` or callback API).
2. For each candidate 0-1 knapsack row `sum a_{ij} x_j <= b_i`, extract `weight[j] = a_{ij}` for `a_{ij} > 0`.
3. Call `bkplift_separate_cut()` (or `kaparisSeedAndOrder` + `bkplift_lift_cover`).
4. Add the cut with `CPXcutcallbackadd` / `CPXXcallbackaddusercuts` (`CPX_LP_LESS_THAN`).

Link order (example):

```bash
g++ my_cplex_sep.cpp -I$BKPLIFT/include -L$BKPLIFT/lib \
    -lbkplift -lcplex -lm -o my_cplex_sep
```

BKPLift does **not** include CPLEX headers; only your separator does.

## Gurobi

Use `GRBsetcallback` with `GRB_CB_MIPNODE` (fractional node) or `GRB_CB_MIPSOL`.

1. `GRBgetcallbackinfo(..., GRB_CB_MIPNODE_SOL, ...)` for `x`.
2. For each 0-1 knapsack row, call `bkplift_separate_cut`.
3. Add the cut with `GRBcbcut` (`GRB_LESS_EQUAL`) or `GRBXaddconstr`.

```cpp
// Inside GRB_CB_MIPNODE:
double rhs = 0.0;
if (bkplift_separate_cut(n, weight, x, capacity, coef, &rhs) == BKPLIFT_C_OK) {
  GRBcbcut(model, n, var_indices, coef, GRB_LESS_EQUAL, rhs);
}
```

## HiGHS / SCIP / FICO Xpress / COPT

Same pattern:

1. Read fractional `x` at the current node.
2. `bkplift_separate` or `bkplift_separate_cut` per 0-1 knapsack row.
3. Register a linear `<=` cut with the solver's cut API.

Consult each solver's cut-callback documentation; BKPLift only produces the cut coefficients.

## CMake consumer project

After installing BKPLift:

```bash
cd BKPLift && mkdir -p build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=$HOME/.local -DBKPLIFT_REDUCTION=ON
cmake --build . --target install
```

Consumer `CMakeLists.txt`:

```cmake
find_package(bkplift CONFIG REQUIRED)
add_library(my_separator my_separator.cpp)
target_link_libraries(my_separator PRIVATE bkplift::bkplift)
```

```cpp
#include <BKPLift.h>
```

## Thread safety and memory

- Each call to `bkplift_lift` / `bkplift_separate` allocates and frees internal DP tables; no persistent global state.
- Safe to call from parallel callbacks **if each thread uses its own local arrays** (`coef`, `seed`, `order`, etc.).
- `bkplift_separate_cut` does not modify `weight` or `x`.

## Build options

| CMake option | Default | Effect |
|--------------|---------|--------|
| `BKPLIFT_REDUCTION` | ON | Corollary 1 capacity reduction in DP |
| `BKPLIFT_BUILD_SHARED` | OFF | Static library (typical for solver linking) |

Enable reduction for production separators: `-DBKPLIFT_REDUCTION=ON`.

## When to use BKPLift vs DLLifting

| Scenario | Library |
|----------|---------|
| Pure 0-1 knapsack cover separation, paper pipeline | **BKPLift** |
| Mixed binary / bounded / unbounded variables | DLLifting |
| `>=` knapsack rows | DLLifting |
| Custom threshold / forced DL or DP | DLLifting |

## See also

- [API.md](API.md) — function reference
- [ALGORITHM.md](ALGORITHM.md) — seed, lifting order, reduction
- `examples/example_separate.cpp` — minimal end-to-end separation
- `examples/example_c_api.c` — C callback-style lifting
