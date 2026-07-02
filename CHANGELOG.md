# Changelog

## [1.0.0] - 2025-06-30

### Added

- Initial release: exact sequential lifting for 0-1 knapsack cover inequalities
- Capacity reduction (`BKPLIFT_REDUCTION`, default ON)
- Minimal-cover seed construction from LP solutions (`BKPLiftSeed.h`)
- `bkplift_separate()` one-call separation API
- C ABI (`bkplift_lift_cover`, `bkplift_separate_cut`)
- CMake package config, examples, and unit tests
