/**
 * @file bkplift_c.h
 * @brief C ABI for BKPLift (solver callbacks and foreign-language bindings).
 */
#ifndef BKPLIFT_C_H
#define BKPLIFT_C_H

#ifdef __cplusplus
extern "C" {
#endif

#define BKPLIFT_C_OK           0
#define BKPLIFT_C_ERR_ALLOC   -1
#define BKPLIFT_C_ERR_ARGS    -2
#define BKPLIFT_C_ERR_INFEAS  -3

/**
 * Lift a 0-1 cover inequality (see BKPLift.h).
 *
 * @param is_at_ub  1 if variable is fixed at 1 (down-lift), else 0 (up-lift).
 */
int bkplift_lift_cover(
    int n,
    double* coef,
    const double* weight,
    const int* is_at_ub,
    int capacity,
    int is_subcap,
    int* seed,
    int n_seed,
    int* lifting_order,
    int n_order,
    double* rhs);

/**
 * Minimal-cover seed + exact sequential lifting from an LP solution.
 */
int bkplift_separate_cut(
    int n,
    const double* weight,
    const double* x,
    int capacity,
    double* coef,
    double* rhs);

#ifdef __cplusplus
}
#endif

#endif /* BKPLIFT_C_H */
