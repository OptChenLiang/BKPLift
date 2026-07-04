# Changelog

## [1.2.0] - 2025-07-05

### Changed

- Journal software layout: single public header `BKPLift.h` and source `BKPLift.cpp`
- Seed construction moved into `bkplift_separate()` (no public seed header)
- C API merged into `BKPLift.h`; removed `bkplift_c.h`
- README rewritten with build instructions and calling examples
- API reference consolidated in `docs/API.md`
- Terminology: "reduction method" replaces "capacity reduction"
- LICENSE copyright corrected; derivative notice moved to `NOTICE`

### Removed

- `include/BKPLiftSeed.h`, `include/bkplift_c.h`, `src/bkplift_c.cpp`

## [1.1.0] - 2025-06-30

### Added

- DL subproblem solver (`BKPLIFT_MODE_DL`) with reduction (DL_R)
- Runtime `mode` and `use_reduction` parameters

## [1.0.0] - 2025-06-30

### Added

- Initial release: exact sequential lifting for 0-1 knapsack cover inequalities
- Reduction method (`BKPLIFT_REDUCTION`, default ON)
- `bkplift_separate()` one-call separation API
- CMake package config, examples, and unit tests
