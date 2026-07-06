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


| Argument        | Direction | Meaning                                                                                                                                                        |
| --------------- | --------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `state`         | in/out    | Optional workspace; `duration_sec` is filled on success. Pass `NULL` to skip.                                                                                  |
| `coef`          | in/out    | On input, seed coefficients (1 on cover members, 0 elsewhere). On output, lifted coefficients.                                                                 |
| `weight`        | in        | Knapsack weights a_j (length `n`).                                                                                                                             |
| `is_at_ub`      | in        | Per variable: `0` = up-lift, `1` = down-lift.                                                                                                                  |
| `capacity`      | in        | Knapsack capacity b.                                                                                                                                           |
| `is_subcap`     | in        | `1` if `capacity` is a residual subcapacity after fixing part of the cover.                                                                                    |
| `seed`          | in        | Indices of seed (cover) variables, in seed order.                                                                                                              |
| `n_seed`        | in        | Length of `seed`.                                                                                                                                              |
| `lifting_order` | in        | Indices of non-seed variables in the order they are lifted.                                                                                                    |
| `n_order`       | in        | Length of `lifting_order`.                                                                                                                                     |
| `rhs`           | out       | Lifted right-hand side.                                                                                                                                        |
| `n`             | in        | Number of variables.                                                                                                                                           |
| `mode`          | in        | `BKPLIFT_MODE_DP` (0) or `BKPLIFT_MODE_DL` (1). Use **DL** when any `weight[j]` is non-integer; DP uses `floor(weight)` and is exact only for integer weights. |
| `use_reduction` | in        | `1` enables DP_R / DL_R; `0` uses DP / DL.                                                                                                                     |


### Lifting variants


| Label | `mode`            | `use_reduction` | When to use                                 |
| ----- | ----------------- | --------------- | ------------------------------------------- |
| DP    | `BKPLIFT_MODE_DP` | `0`             | Integer weights only                        |
| DL    | `BKPLIFT_MODE_DL` | `0`             | General weights (including fractional)      |
| DP_R  | `BKPLIFT_MODE_DP` | `1`             | Integer weights + reduction                 |
| DL_R  | `BKPLIFT_MODE_DL` | `1`             | Fractional (or general) weights + reduction |


Compile-time reduction support is enabled by default (`REDUCTION=1`). To disable:

```bash
make REDUCTION=0
```

### Example (fractional weights)

Knapsack \sum_j a_j x_j \le b with **fractional** weights a = (2.5, 3.5, 4.0) and capacity b = 5.  
Variables {0,1} form a minimal cover. Lift variable 2 with seed {0,1} and order {2}.  
Use **DL_R** (`BKPLIFT_MODE_DL`, `use_reduction = 1`). **Do not use DP** on this row — DP discretizes weights to integers and is not valid for fractional knapsack coefficients.

**Input**


| Field           | Value             |
| --------------- | ----------------- |
| `n`             | 3                 |
| `weight`        | `[2.5, 3.5, 4.0]` |
| `coef` (seed)   | `[1, 1, 0]`       |
| `is_at_ub`      | `[0, 0, 0]`       |
| `capacity`      | `5`               |
| `is_subcap`     | `0`               |
| `seed`          | `[0, 1]`          |
| `lifting_order` | `[2]`             |
| `mode`          | `BKPLIFT_MODE_DL` |
| `use_reduction` | `1` (DL_R)        |


**Output**


| Field           | Value        |
| --------------- | ------------ |
| `coef` (lifted) | `[1, 1, 2]`  |
| `rhs`           | `2`          |
| Return          | `BKPLIFT_OK` |


Lifted inequality: x_0 + x_1 + 2 x_2 \le 2.

```cpp
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 3;
   double coef[] = {1.0, 1.0, 0.0};
   double weight[] = {2.5, 3.5, 4.0};
   int is_at_ub[] = {0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs = 0.0;

   BKPLift state;
   if (bkplift_lift(&state, coef, weight, is_at_ub, 5, 0,
            seed, 2, order, 1, &rhs, n, BKPLIFT_MODE_DL, 1) != BKPLIFT_OK)
      return 1;

   for (int i = 0; i < n; i++) {
      if (coef[i] > BKPLIFT_EPS)
         std::printf("%.4f*x_%d + ", coef[i], i);
   }
   std::printf("<= %.4f  (%.4f s)\n", rhs, state.duration_sec);
   return 0;
}
```

The instance starts from the unit cover x_0 + x_1 \le 1 on the minimal cover. Variable x_2 is up-lifted in the prescribed order. The call writes the lifted coefficients into `coef[]` and the right-hand side into `rhs`—here \alpha_2 = 2 and \beta = 2, giving x_0 + x_1 + 2 x_2 \le 2. The program prints that inequality from the returned arrays.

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