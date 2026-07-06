/**
 * @file BKPLift.h
 * @brief Standalone C/C++ library for exact sequential lifting on binary knapsack set.
 */
#ifndef BKPLIFT_H
#define BKPLIFT_H

#include <math.h>
#include <stddef.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef BKPLIFT_API
#  if defined(_WIN32) && defined(BKPLIFT_BUILD_SHARED)
#    ifdef BKPLIFT_EXPORTS
#      define BKPLIFT_API __declspec(dllexport)
#    else
#      define BKPLIFT_API __declspec(dllimport)
#    endif
#  else
#    define BKPLIFT_API
#  endif
#endif

#define BKPLIFT_EPS        1e-6
#define BKPLIFT_INF        1e+20
#define BKPLIFT_OK           0
#define BKPLIFT_ERR_ALLOC   -1
#define BKPLIFT_ERR_ARGS    -2
#define BKPLIFT_ERR_INFEAS  -3
#define BKPLIFT_MODE_DP      0
#define BKPLIFT_MODE_DL      1

#define BKPLIFT_C_OK         BKPLIFT_OK
#define BKPLIFT_C_ERR_ALLOC  BKPLIFT_ERR_ALLOC
#define BKPLIFT_C_ERR_ARGS   BKPLIFT_ERR_ARGS
#define BKPLIFT_C_ERR_INFEAS BKPLIFT_ERR_INFEAS
#define BKPLIFT_C_MODE_DP    BKPLIFT_MODE_DP
#define BKPLIFT_C_MODE_DL    BKPLIFT_MODE_DL

typedef double BKPLiftCoef;
typedef double BKPLiftWeight;
typedef int BKPLiftCap;

/** Optional workspace; may be NULL. */
typedef struct BKPLift {
   double duration_sec;
} BKPLift;

/**
 * Exact sequential lifting on binary knapsack set (prescribed seed and lifting order).
 *
 * @param state          Optional; receives duration_sec on output.
 * @param use_reduction  1 = DP_R / DL_R; 0 = DP / DL.
 */
BKPLIFT_API int bkplift_lift(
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
      int n,
      int mode,
      int use_reduction);

/** Separate on binary knapsack set: minimal-cover seed from LP point x, then lift. */
BKPLIFT_API int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,
      double* rhs,
      int mode,
      int use_reduction);

BKPLIFT_API int bkplift_lift_cover(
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
      double* rhs,
      int mode,
      int use_reduction);

BKPLIFT_API int bkplift_separate_cut(
      int n,
      const double* weight,
      const double* x,
      int capacity,
      double* coef,
      double* rhs,
      int mode,
      int use_reduction);

#ifdef __cplusplus
}
#endif

#endif /* BKPLIFT_H */
