# BKPLift API Reference

## C++ lifting

```cpp
int bkplift_lift(
      BKPLift* state,
      BKPLiftCoef* coef,
      const BKPLiftWeight* weight,
      const int* is_at_ub,
      BKPLiftCap capacity,
      int is_subcap,
      int* seed,
      int n_seed,
      int* lifting_order,
      int n_order,
      double* rhs,
      int n);
```

| Parameter | Meaning |
|-----------|---------|
| `coef` | Seed coefficients on input (typically 1 on `seed`); lifted on output |
| `weight` | Knapsack weights \(w_i\) |
| `is_at_ub` | `1` = variable fixed at 1 (down-lift); `0` = fixed at 0 (up-lift) |
| `capacity` | Knapsack rhs \(b\) |
| `is_subcap` | `1` if `capacity` is residual subcapacity after fixing variables at 1 |
| `seed` | Indices in the initial cover |
| `lifting_order` | Remaining variables in lifting sequence |

Returns `BKPLIFT_OK` (0) on success.

## C++ separation

```cpp
int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,
      double* rhs);
```

Builds a minimal cover from `x`, lifts coefficients, writes the cut to `coef` and `rhs`.

Returns `BKPLIFT_ERR_INFEAS` when no cover exists (LP point does not admit a cover cut).

## Seed construction (Kaparis & Lopes, 2008)

```cpp
#include <BKPLiftSeed.h>

bool bkplift_seed::kaparisSeedAndOrder(
      int n, const BKPLiftWeight* weight, const double* x,
      BKPLiftCoef* coef, int* is_at_ub,
      int* seed, int& n_seed,
      int* lifting_order, int& n_lifting_order,
      BKPLiftCap capacity);
```

`minimalCoverFromLp` is a backward-compatible alias.

Implements the paper procedure:

1. \(N^0 = \{j : x_j^* = 0\}\), \(N^1 = \{j : x_j^* = 1\}\), \(S_i = \{j : a_{ij} > 0\}\).
2. Minimal cover \(C \subseteq S_i\) (non-increasing weight greedy + lightest removal).
3. Lifting order: up \(S_i \setminus (C \cup N^0)\); down \(C \cap N^1\); up \((S_i \cap N^0) \setminus C\).

## C ABI

```c
int bkplift_lift_cover(int n, double* coef, const double* weight,
      const int* is_at_ub, int capacity, int is_subcap,
      int* seed, int n_seed, int* lifting_order, int n_order, double* rhs);

int bkplift_separate_cut(int n, const double* weight, const double* x,
      int capacity, double* coef, double* rhs);
```

Return codes: `BKPLIFT_C_OK`, `BKPLIFT_C_ERR_ALLOC`, `BKPLIFT_C_ERR_ARGS`, `BKPLIFT_C_ERR_INFEAS`.

## Build flag

Define `BKPLIFT_ENABLE_REDUCTION` (set automatically when `BKPLIFT_REDUCTION=ON` in CMake) to enable capacity reduction.
