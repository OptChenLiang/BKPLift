# Integrating BKPLift with MIP solvers

BKPLift is a **library**, not a solver plugin. Call it from a **user-cut callback** or a
**custom separator** when you have a 0-1 knapsack row and the fractional LP solution `x*`.

Include a single header:

```cpp
#include <BKPLift.h>
```

## Data mapping

| BKPLift | MIP meaning |
|---------|-------------|
| `weight[j]` | Knapsack coefficient `a_{ij}` |
| `x[j]` | Fractional LP value `x_j^*` |
| `coef[j]` | Output cut coefficient |
| `rhs` | Output cut rhs |
| `capacity` | Knapsack rhs `b_i` |
| `is_at_ub[j]` | `1` = down-lift; `0` = up-lift |

Cuts are emitted as `sum_j coef[j] * x_j <= rhs`.

## One-call separation (recommended)

```cpp
bool try_add_cover_cut(const double* weight, const double* x, int n, int capacity) {
  std::vector<double> coef(n, 0.0);
  double rhs = 0.0;

  if (bkplift_separate(weight, x, n, capacity, coef.data(), &rhs,
                       BKPLIFT_MODE_DL, 1) != BKPLIFT_OK)
    return false;

  double lhs = 0.0;
  for (int j = 0; j < n; ++j)
    lhs += coef[j] * x[j];
  if (lhs <= rhs + BKPLIFT_EPS)
    return false;

  // solver->addCut(n, indices, coef, '<=', rhs);
  return true;
}
```

## Lift a prescribed seed

```cpp
double rhs = 0.0;
bkplift_lift(nullptr, coef, weight, is_at_ub, capacity, 0,
      seed, n_seed, order, n_order, &rhs, n,
      BKPLIFT_MODE_DL, 1);
```

## C callbacks

```c
#include <BKPLift.h>

int rc = bkplift_separate_cut(n, weight, x, capacity, coef, &rhs,
      BKPLIFT_C_MODE_DL, 1);
```

## CPLEX / Gurobi / HiGHS / others

1. Read fractional `x` at the current node.
2. Call `bkplift_separate_cut` per 0-1 knapsack row.
3. Add the returned linear `<=` cut via the solver API.

BKPLift does not include solver headers.

## CMake consumer

```cmake
find_package(bkplift CONFIG REQUIRED)
target_link_libraries(my_separator PRIVATE bkplift::bkplift)
```

## Lifting variants

| Label | `mode` | `use_reduction` |
|-------|--------|-----------------|
| DP | `BKPLIFT_MODE_DP` | 0 |
| DL | `BKPLIFT_MODE_DL` | 0 |
| DP_R | `BKPLIFT_MODE_DP` | 1 |
| DL_R | `BKPLIFT_MODE_DL` | 1 |

## See also

- [API.md](API.md)
- [ALGORITHM.md](ALGORITHM.md)
- [../examples/](../examples/)
