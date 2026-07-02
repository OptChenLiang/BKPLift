/**
 * @file BKPLift.h
 * @brief Exact sequential coefficient lifting for 0-1 knapsack cover inequalities.
 *
 * Problem setting (publication companion to the sequential lifting paper):
 *   Knapsack row:  sum_i w_i x_i <= b,  x_i in {0,1}.
 *   Seed cover:    sum_{i in S} x_i <= |S| - 1  (coefficients 1 on S).
 *   Output cut:    sum_i alpha_i x_i <= rhs  with exact sequential lifting.
 *
 * Optional capacity reduction (compile-time BKPLIFT_REDUCTION) shrinks DP tables
 * using the residual weight bound L = sum_{i not fixed at 1} w_i.
 */
#ifndef BKPLIFT_H
#define BKPLIFT_H

#include <math.h>
#include <stddef.h>
#include <time.h>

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

#define BKPLIFT_EPS 1e-6
#define BKPLIFT_INF 1e+20

#define BKPLIFT_OK           0
#define BKPLIFT_ERR_ALLOC   -1
#define BKPLIFT_ERR_ARGS    -2
#define BKPLIFT_ERR_INFEAS  -3

typedef double BKPLiftCoef;
typedef double BKPLiftWeight;
typedef int BKPLiftCap;

typedef struct BKPLift {
   BKPLiftCoef*       coef;
   BKPLiftWeight*     weight;
   int*               is_at_ub;
   int*               seed;
   int                n_seed;
   int*               lifting_order;
   int                n_lifting_order;
   BKPLiftCap         subcap;
   BKPLiftCap         cap;
   int                n;
   double*            dp;
   double             rhs;
   double             tableleft;
   int                reduction_active;
   double             duration_sec;
} BKPLift;

static inline double bkplift_abs(double a) { return fabs(a); }

static inline int bkplift_is_zero(double a) {
   return bkplift_abs(a) <= BKPLIFT_EPS;
}

static inline int bkplift_is_le(double a, double b) {
   return a <= b + BKPLIFT_EPS;
}

static inline int bkplift_is_lt(double a, double b) {
   return a < b - BKPLIFT_EPS;
}

static inline int bkplift_is_ge(double a, double b) {
   return a + BKPLIFT_EPS >= b;
}

static inline int bkplift_is_eq(double a, double b) {
   return bkplift_is_zero(a - b);
}

static inline int bkplift_floor_int(double a) {
   return (int)floor(a + BKPLIFT_EPS);
}

static inline int bkplift_ceil_int(double a) {
   return (int)ceil(a - BKPLIFT_EPS);
}

static inline double bkplift_elapsed_sec(void) {
   return (double)clock() / (double)CLOCKS_PER_SEC;
}

/**
 * Lift a 0-1 cover inequality with a prescribed seed set and lifting order.
 *
 * @param state          Caller-owned struct; cleared on entry.
 * @param coef           Coefficients (seed values in, lifted values out).
 * @param weight         Knapsack weights w_i (non-negative).
 * @param is_at_ub       1 if variable i is fixed at 1 for down-lifting; else 0.
 * @param capacity       Knapsack rhs b.
 * @param is_subcap      1 if capacity is residual after fixing variables at 1.
 * @param seed           Indices in the seed cover (length n_seed).
 * @param n_seed         Number of seed indices (> 0).
 * @param lifting_order  Remaining variables in lifting sequence.
 * @param n_order        Length of lifting_order.
 * @param rhs            Output lifted inequality rhs.
 * @param n              Number of variables.
 * @return BKPLIFT_OK on success.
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
      int n);

/**
 * End-to-end separation: build a minimal cover seed from an LP point, then lift.
 *
 * @param weight    Knapsack weights.
 * @param x         Fractional LP solution (x_i in [0,1]).
 * @param n         Number of binary variables.
 * @param capacity  Knapsack capacity b.
 * @param coef      Output lifted coefficients (zeroed then filled).
 * @param rhs       Output lifted rhs.
 * @return BKPLIFT_OK if a violated cut is produced; BKPLIFT_ERR_INFEAS if none.
 */
BKPLIFT_API int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,
      double* rhs);

#endif /* BKPLIFT_H */
