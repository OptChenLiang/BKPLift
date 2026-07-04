# BKPLift API Reference

All symbols are declared in `include/BKPLift.h`.

## Return codes

| Code | Value | Meaning |
|------|-------|---------|
| `BKPLIFT_OK` | 0 | Success |
| `BKPLIFT_ERR_ALLOC` | -1 | Memory allocation failed |
| `BKPLIFT_ERR_ARGS` | -2 | Invalid arguments |
| `BKPLIFT_ERR_INFEAS` | -3 | No cover exists at the LP point |

C aliases: `BKPLIFT_C_OK`, `BKPLIFT_C_ERR_*`.

## Lifting modes

| Constant | Value | Variant |
|----------|-------|---------|
| `BKPLIFT_MODE_DP` | 0 | Dense DP table |
| `BKPLIFT_MODE_DL` | 1 | Dominance-list table |

Set `use_reduction = 1` for DP_R / DL_R (requires `BKPLIFT_REDUCTION=ON` at build time).

## `bkplift_lift`

Lift a 0-1 cover inequality with a prescribed seed and lifting order.

```c
int bkplift_lift(
      BKPLift* state,           /* optional; receives duration_sec */
      BKPLiftCoef* coef,        /* in: seed values; out: lifted coefs */
      const BKPLiftWeight* weight,
      const int* is_at_ub,      /* 1=down-lift, 0=up-lift per variable */
      BKPLiftCap capacity,      /* knapsack rhs b */
      int is_subcap,            /* 1 if capacity is residual subcapacity */
      int* seed,
      int n_seed,
      int* lifting_order,
      int n_order,
      double* rhs,              /* output lifted rhs */
      int n,
      int mode,
      int use_reduction);
```

## `bkplift_separate`

Construct a minimal-cover seed from fractional LP solution `x`, then lift.

```c
int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,        /* output; zeroed then filled */
      double* rhs,
      int mode,
      int use_reduction);
```

Returns `BKPLIFT_ERR_INFEAS` when no cover exists at `x`.

Seed construction and lifting order are performed internally (minimal cover on
\(S_i = \{j : a_{ij} > 0\}\), three-phase sequential order).

## C wrappers

```c
int bkplift_lift_cover(int n, double* coef, const double* weight,
      const int* is_at_ub, int capacity, int is_subcap,
      int* seed, int n_seed, int* lifting_order, int n_order,
      double* rhs, int mode, int use_reduction);

int bkplift_separate_cut(int n, const double* weight, const double* x,
      int capacity, double* coef, double* rhs,
      int mode, int use_reduction);
```

`state` is not required for the C wrappers.

## Types

```c
typedef double BKPLiftCoef;
typedef double BKPLiftWeight;
typedef int    BKPLiftCap;

typedef struct BKPLift {
   double duration_sec;   /* set by bkplift_lift when state != NULL */
} BKPLift;
```

## Build flag

`BKPLIFT_ENABLE_REDUCTION` is defined when CMake option `BKPLIFT_REDUCTION=ON`
(default). When undefined, `use_reduction` is ignored at runtime.

## See also

- [ALGORITHM.md](ALGORITHM.md) — lifting kernels and reduction method
- [INTEGRATION_SOLVERS.md](INTEGRATION_SOLVERS.md) — MIP solver callbacks
- [../examples/](../examples/) — runnable examples
