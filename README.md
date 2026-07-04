# BKPLift

**BKPLift** is a standalone C/C++ library for **exact sequential coefficient lifting** on **0-1 knapsack** cover inequalities. It implements the lifting kernels **DP**, **DL**, **DP_R**, and **DL_R**, together with a **reduction method** that restricts subproblem updates to a reduced index range.

Repository: <http://159.226.92.34:8000/wangxintong/bkplift>

## Scope

- 0-1 variables, knapsack rows \(\sum_j a_{ij} x_j \le b_i\)
- Exact sequential up/down lifting with four kernel variants
- End-to-end separation from a fractional LP solution
- No dependency on external optimization libraries

## Requirements

- C++11 compiler (GCC, Clang, or MSVC)
- CMake 3.14+

## Build and test

```bash
git clone git@159.226.92.34:wangxintong/bkplift.git
cd bkplift
mkdir -p build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=$HOME/.local \
         -DBKPLIFT_REDUCTION=ON \
         -DBKPLIFT_BUILD_EXAMPLES=ON \
         -DBKPLIFT_BUILD_TESTS=ON
cmake --build .
ctest
cmake --install .
```

## How to call the library

All public symbols are declared in a single header, `include/BKPLift.h`.

### 1. Lift a prescribed seed cover (C++)

```cpp
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 3;
   double coef[] = {1.0, 1.0, 0.0};      /* seed coefficients */
   double weight[] = {2.0, 3.0, 4.0};
   int is_at_ub[] = {0, 0, 0};           /* 0=up-lift, 1=down-lift */
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs = 0.0;

   BKPLift workspace;
   int rc = bkplift_lift(&workspace, coef, weight, is_at_ub,
            4, 0, seed, 2, order, 1, &rhs, n,
            BKPLIFT_MODE_DL, 1);         /* DL_R */

   if (rc != BKPLIFT_OK) return 1;
   std::printf("rhs = %.4f\n", rhs);
   return 0;
}
```

### 2. Separate a cut from an LP solution (C++)

```cpp
#include <BKPLift.h>

void separate(const double* weight, const double* x, int n, int capacity) {
   double coef[/*n*/];
   double rhs = 0.0;

   if (bkplift_separate(weight, x, n, capacity, coef, &rhs,
            BKPLIFT_MODE_DL, 1) != BKPLIFT_OK)
      return;  /* no cover at x */

   /* add inequality: sum_j coef[j]*x_j <= rhs */
}
```

### 3. C interface (solver callbacks)

```c
#include <BKPLift.h>

int add_cut(const double* weight, const double* x, int n, int cap) {
   double coef[/*n*/];
   double rhs = 0.0;
   return bkplift_separate_cut(n, weight, x, cap, coef, &rhs,
            BKPLIFT_C_MODE_DL, 1);
}
```

### 4. Link with CMake

```cmake
find_package(bkplift CONFIG REQUIRED)
target_link_libraries(my_separator PRIVATE bkplift::bkplift)
```

### 5. Manual link

```bash
g++ -O2 my_app.cpp -I/path/to/bkplift/include \
    -L/path/to/lib -lbkplift -lm -o my_app
```

Full API reference: [docs/API.md](docs/API.md).  
Solver integration: [docs/INTEGRATION_SOLVERS.md](docs/INTEGRATION_SOLVERS.md).  
Runnable examples: [examples/](examples/).

## Lifting variants

| Label | `mode` | `use_reduction` |
|-------|--------|-----------------|
| DP | `BKPLIFT_MODE_DP` | `0` |
| DL | `BKPLIFT_MODE_DL` | `0` |
| DP_R | `BKPLIFT_MODE_DP` | `1` |
| DL_R | `BKPLIFT_MODE_DL` | `1` |

## Project layout

```
bkplift/
├── include/BKPLift.h    # sole public header
├── src/BKPLift.cpp      # implementation
├── examples/            # usage examples
├── tests/               # unit tests
├── docs/                # API, algorithm, integration
├── cmake/
├── LICENSE
└── NOTICE
```

## CMake options

| Option | Default | Meaning |
|--------|---------|---------|
| `BKPLIFT_REDUCTION` | ON | Compile reduction method support |
| `BKPLIFT_BUILD_EXAMPLES` | ON | Build `examples/` |
| `BKPLIFT_BUILD_TESTS` | ON | Build and register tests |
| `BKPLIFT_BUILD_SHARED` | OFF | Shared instead of static library |

## License

MIT License — see [LICENSE](LICENSE). Algorithmic lineage is noted in [NOTICE](NOTICE).

## Citation

If you use BKPLift in research, please cite the associated sequential lifting paper and this repository.
