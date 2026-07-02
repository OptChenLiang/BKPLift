# BKPLift

**BKPLift** is a standalone C/C++ library for **exact sequential coefficient lifting** on **0-1 knapsack** cover inequalities. It implements the capacity-reduction scheme and LP-guided minimal-cover seed construction described in *Efficient exact sequential lifting algorithm* (companion software for the paper).

## Scope

| Supported | Not supported (use [DLLifting](../DLLifting) instead) |
|-----------|------------------------------------------------------|
| Binary variables \(x_i \in \{0,1\}\) | General upper bounds \(u_i > 1\) |
| Knapsack \(\sum w_i x_i \le b\) | \(\ge\) knapsack rows |
| Capacity reduction | DL/DP hybrid switching |
| Minimal-cover seed from LP | — |

## Features

- Exact sequential up/down lifting for 0-1 knapsack covers
- Optional **capacity reduction** (`BKPLIFT_REDUCTION`, default ON)
- **Kaparis & Lopes (2008) seed** + three-phase lifting order (`BKPLiftSeed.h`)
- One-call separation: `bkplift_separate()`
- C++ API (`bkplift_lift`) and stable **C ABI** (`bkplift_lift_cover`)
- CMake package config for `find_package(bkplift)`
- No external solver dependencies

## Quick start

```bash
cd BKPLift
mkdir -p build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=$HOME/.local \
         -DBKPLIFT_REDUCTION=ON \
         -DBKPLIFT_BUILD_EXAMPLES=ON \
         -DBKPLIFT_BUILD_TESTS=ON
cmake --build .
ctest
cmake --install .
```

## Use in your project

### CMake

```cmake
find_package(bkplift CONFIG REQUIRED)
add_executable(my_separator my_separator.cpp)
target_link_libraries(my_separator PRIVATE bkplift::bkplift)
```

```cpp
#include <BKPLift.h>
```

### Manual link

```bash
g++ -O2 my_app.cpp -I/path/to/BKPLift/include -L/path/to/lib -lbkplift -lm -o my_app
```

### C API

```c
#include <bkplift_c.h>
```

See `examples/example_basic.cpp`, `examples/example_separate.cpp`, and `examples/example_c_api.c`.

## Public API

| Entry | Language | Description |
|-------|----------|-------------|
| `bkplift_lift()` | C++ | Lift a prescribed seed cover |
| `bkplift_separate()` | C++ | Seed + lift from LP point |
| `bkplift_lift_cover()` | C | Lift wrapper |
| `bkplift_separate_cut()` | C | Separation wrapper |
| `bkplift_seed::kaparisSeedAndOrder()` | C++ | Kaparis & Lopes (2008) seed + order |
| `bkplift_seed::minimalCoverFromLp()` | C++ | Alias for `kaparisSeedAndOrder` |

Full reference: [docs/API.md](docs/API.md). Algorithm details: [docs/ALGORITHM.md](docs/ALGORITHM.md). Solver integration (CPLEX, Gurobi, …): [docs/INTEGRATION_SOLVERS.md](docs/INTEGRATION_SOLVERS.md).

## Project layout

```
BKPLift/
├── include/             # Public headers (BKPLift.h, BKPLiftSeed.h, bkplift_c.h)
├── src/                 # Library implementation
├── examples/            # Minimal usage examples
├── tests/               # Unit tests
├── docs/                # API and algorithm documentation
├── cmake/               # CMake package config template
└── CHANGELOG.md
```

## CMake options

| Option | Default | Meaning |
|--------|---------|---------|
| `BKPLIFT_BUILD_SHARED` | OFF | Build shared library |
| `BKPLIFT_REDUCTION` | ON | Capacity reduction during DP |
| `BKPLIFT_BUILD_EXAMPLES` | ON | Example binaries |
| `BKPLIFT_BUILD_TESTS` | ON | `test_bkplift`, `test_seed` |

## Relation to DLLifting

BKPLift is derived from [DLLifting](../DLLifting): the lifting kernel and reduction logic follow the same sequential DP scheme, specialized to binary variables. DLLifting remains the general-purpose library for mixed-bounded and \(\ge\) knapsack rows.

## License

MIT License — see [LICENSE](LICENSE).

## Citation

If you use this library in research, please cite the sequential lifting paper and this repository.
