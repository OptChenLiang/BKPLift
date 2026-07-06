# BKPLift

**BKPLift** is a standalone C/C++ library for **exact sequential coefficient lifting** on **binary knapsack** cover inequalities. It implements the lifting settings **DP**, **DL**, together with a **reduction method** (**DP_R** and **DL_R**).

## Scope

- Binary variables, knapsack rows \sum_j a_{ij} x_j \le b_i
- Exact sequential up/down lifting with four settings
- End-to-end separation from a fractional LP solution (`bkplift_separate`)
- No dependency on external optimization libraries

## Requirements

- C++11 compiler (GCC, Clang, or MSVC)
- GNU Make

## API

All public symbols are declared in `include/BKPLift.h`.

### Types

```c
typedef double BKPLiftCoef;
typedef double BKPLiftWeight;
typedef int    BKPLiftCap;

typedef struct BKPLift {
   double duration_sec;   /* set by bkplift_lift when state != NULL */
} BKPLift;
```

### `bkplift_lift`

Lift a binary cover inequality with a prescribed seed and lifting order.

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

**Return value:** `BKPLIFT_OK` (0) on success; negative error code otherwise.


| Argument        | Direction | Meaning                                                                                        |
| --------------- | --------- | ---------------------------------------------------------------------------------------------- |
| `state`         | in/out    | Optional workspace; `duration_sec` is filled on success. Pass `NULL` to skip.                  |
| `coef`          | in/out    | On input, seed coefficients (1 on cover members, 0 elsewhere). On output, lifted coefficients. |
| `weight`        | in        | Knapsack weights a_j (length `n`).                                                             |
| `is_at_ub`      | in        | Per variable: `0` = up-lift, `1` = down-lift.                                                  |
| `capacity`      | in        | Knapsack capacity b.                                                                           |
| `is_subcap`     | in        | `1` if `capacity` is a residual subcapacity after fixing part of the cover.                    |
| `seed`          | in        | Indices of seed (cover) variables, in seed order.                                              |
| `n_seed`        | in        | Length of `seed`.                                                                              |
| `lifting_order` | in        | Indices of non-seed variables in the order they are lifted.                                    |
| `n_order`       | in        | Length of `lifting_order`.                                                                     |
| `rhs`           | out       | Lifted right-hand side.                                                                        |
| `n`             | in        | Number of variables.                                                                           |
| `mode`          | in        | `BKPLIFT_MODE_DP` (0) or `BKPLIFT_MODE_DL` (1).                                                |
| `use_reduction` | in        | `1` enables DP_R / DL_R; `0` uses DP / DL.                                                     |


### Lifting variants


| Label | `mode`            | `use_reduction` |
| ----- | ----------------- | --------------- |
| DP    | `BKPLIFT_MODE_DP` | `0`             |
| DL    | `BKPLIFT_MODE_DL` | `0`             |
| DP_R  | `BKPLIFT_MODE_DP` | `1`             |
| DL_R  | `BKPLIFT_MODE_DL` | `1`             |


Compile-time reduction support is enabled by default (`REDUCTION=1`). To disable:

```bash
make REDUCTION=0
```

### Example (fractional knapsack cover)

Knapsack \sum_j a_j x_j \le b with weights a = (5,4,3,2), capacity b = 8.  
A fractional LP point x = (0.6,0.5,0.4,0) violates the unit cover on variables 0,1. Lift with seed 0,1 and order 2,3:

**Input**


| Field           | Value             |
| --------------- | ----------------- |
| `n`             | 4                 |
| `weight`        | `[5, 4, 3, 2]`    |
| `coef` (seed)   | `[1, 1, 0, 0]`    |
| `is_at_ub`      | `[0, 0, 0, 0]`    |
| `capacity`      | `8`               |
| `is_subcap`     | `0`               |
| `seed`          | `[0, 1]`          |
| `lifting_order` | `[2, 3]`          |
| `mode`          | `BKPLIFT_MODE_DP` |
| `use_reduction` | `1` (DP_R)        |


**Output**


| Field           | Value          |
| --------------- | -------------- |
| `coef` (lifted) | `[1, 1, 0, 0]` |
| `rhs`           | `1`            |
| Return          | `BKPLIFT_OK`   |


The lifted cut x_0 + x_1 \le 1 is violated at x: 0.6 + 0.5 - 1 = 0.1.

```cpp
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 4;
   double coef[] = {1.0, 1.0, 0.0, 0.0};
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   int is_at_ub[] = {0, 0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2, 3};
   double rhs = 0.0;

   BKPLift state;
   if (bkplift_lift(&state, coef, weight, is_at_ub, 8, 0,
            seed, 2, order, 2, &rhs, n, BKPLIFT_MODE_DP, 1) != BKPLIFT_OK)
      return 1;

   std::printf("x_0 + x_1 <= %.4f  (%.4f s)\n", rhs, state.duration_sec);
   return 0;
}
```

To obtain the seed and lifting order automatically from an LP solution, use `bkplift_separate(weight, x, n, capacity, coef, &rhs, mode, use_reduction)` (see `examples/example.cpp`).

## Project layout

```
bkplift/
├── include/BKPLift.h    # sole public header
├── src/BKPLift.cpp      # implementation
├── examples/            # usage examples
├── tests/               # unit tests
├── Makefile
└── LICENSE
```

## License

MIT License — see [LICENSE](LICENSE).

## Citation

If you use BKPLift in research, please cite the associated sequential lifting paper and this repository.