# BKPLift

**BKPLift** is a standalone C/C++ library for exact sequential lifting on binary knapsack set. It implements the lifting kernels **DP**, **DL**, and the reduction variants **DP_R** and **DL_R**.

## Scope

- Binary knapsack set \(\mathcal{X}=\{x\in\{0,1\}^n:\sum_j a_j x_j\le b\}\)
- Exact sequential up/down lifting (DP, DL, DP_R, DL_R)
- End-to-end separation from a fractional LP solution (`bkplift_separate`)
- No dependency on external optimization libraries

## Requirements

- C++11 compiler (GCC, Clang, or MSVC)
- GNU Make

## Build


| Target          | Command        | What it does                                                                                                                 |
| --------------- | -------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| Library only    | `make`         | Compile `src/BKPLift.cpp` and produce the shared library `libbkplift.so`. Does not build or run tests or examples.           |
| Unit tests      | `make test`    | Build `libbkplift.so` and the `test_bkplift` binary, then run the test suite. Fails if any test fails.                       |
| Example program | `make example` | Build `libbkplift.so` and the `example` binary (see `examples/example.cpp`). Does not run it; execute `./example` afterward. |


Compile-time reduction support is enabled by default (`REDUCTION=1`). To disable:

```bash
make REDUCTION=0
make test REDUCTION=0
```

Link your own program against the shared library:

```bash
g++ -O2 my_app.cpp -Iinclude -L. -lbkplift -Wl,-rpath,'$ORIGIN' -lm -o my_app
```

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

Lift on binary knapsack set with a prescribed seed and lifting order.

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


### Example (Wang et al.)

From *Efficient exact sequential lifting algorithm for binary knapsack set* (Wang, Chen, Wei, Dai). Consider
\[
\mathcal{X}=\Big\{x\in\{0,1\}^7:\;
3x_1+4x_2+5x_3+4x_4+2x_5+3x_6+6x_7\le 18\Big\}.
\]
Let \(C=\{1,2,3\}\), \(N_0=\{4,6\}\), \(N_1=\{5,7\}\), and lift in the order \(\{4,5,6,7\}\). On the restricted set with \(x_4=x_6=0\), \(x_5=x_7=1\) and residual capacity \(b^3=10\), the seed inequality is \(x_1+x_2+x_3\le 2\). All weights are integers, so **DP_R** is used (`BKPLIFT_MODE_DP`, `use_reduction = 1`).

**Input** (0-based indices in code: \(x_1\!\mapsto\!0,\ldots,x_7\!\mapsto\!6\))


| Field           | Value                           |
| --------------- | ------------------------------- |
| `n`             | 7                               |
| `weight`        | `[3, 4, 5, 4, 2, 3, 6]`         |
| `coef` (seed)   | `[1, 1, 1, 0, 0, 0, 0]`         |
| `is_at_ub`      | `[0, 0, 0, 0, 1, 0, 1]`         |
| `capacity`      | `10` (\(b^3\))                  |
| `is_subcap`     | `1`                             |
| `seed`          | `[0, 1, 2]` (\(x_1,x_2,x_3\))       |
| `lifting_order` | `[3, 4, 5, 6]` (\(x_4,\ldots,x_7\)) |
| `mode`          | `BKPLIFT_MODE_DP`               |
| `use_reduction` | `1` (DP_R)                      |


**Output**


| Field           | Value                   |
| --------------- | ----------------------- |
| `coef` (lifted) | `[1, 1, 1, 1, 1, 0, 2]` |
| `rhs`           | `5`                     |
| Return          | `BKPLIFT_OK`            |


Sequential lifting coefficients on \(\{x_4,x_5,x_6,x_7\}\): \(1,\,1,\,0,\,2\).

```cpp
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 7;
   double coef[] = {1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
   double weight[] = {3.0, 4.0, 5.0, 4.0, 2.0, 3.0, 6.0};
   int is_at_ub[] = {0, 0, 0, 0, 1, 0, 1};  /* N_1 = {x5, x7}: down-lift */
   int seed[] = {0, 1, 2};                   /* C = {x1, x2, x3} */
   int order[] = {3, 4, 5, 6};               /* lift x4, x5, x6, x7 */
   double rhs = 0.0;

   BKPLift state;
   if (bkplift_lift(&state, coef, weight, is_at_ub, 10, 1,
            seed, 3, order, 4, &rhs, n, BKPLIFT_MODE_DP, 1) != BKPLIFT_OK)
      return 1;

   for (int i = 0; i < n; i++) {
      if (coef[i] > BKPLIFT_EPS)
         std::printf("%.4f*x_%d + ", coef[i], i + 1);
   }
   std::printf("<= %.4f  (%.4f s)\n", rhs, state.duration_sec);
   return 0;
}
```

Starting from \(\beta^3=2\), up-lifting \(x_4\) and \(x_6\) and down-lifting \(x_5\) and \(x_7\) yields \(\alpha_4=1\), \(\alpha_5=1\), \(\alpha_6=0\), \(\alpha_7=2\), and \(\beta=5\). The final cut is \(x_1+x_2+x_3+x_4+x_5+2x_7\le 5\).

To obtain the seed and lifting order automatically from an LP solution, use `bkplift_separate(weight, x, n, capacity, coef, &rhs, mode, use_reduction)` (see `examples/example.cpp`).

## Project layout

```
bkplift/
├── include/BKPLift.h    # public header (binary knapsack set lifting)
├── src/BKPLift.cpp      # exact sequential lifting implementation
├── libbkplift.so        # built by make (shared library)
├── examples/            # usage examples
├── tests/               # unit tests
├── Makefile
└── LICENSE
```

## License

MIT License — see [LICENSE](LICENSE).

## Citation

If you use BKPLift in research, please cite Wang, Chen, Wei, and Dai, *Efficient exact sequential lifting algorithm for binary knapsack set*, and this repository.