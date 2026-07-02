#include <BKPLift.h>
#include <bkplift_c.h>

#include <cstring>

extern "C" int bkplift_lift_cover(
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
    double* rhs) {
   if (n <= 0 || coef == nullptr || weight == nullptr || is_at_ub == nullptr
         || rhs == nullptr)
      return BKPLIFT_C_ERR_ARGS;
   if (n_seed > 0 && seed == nullptr)
      return BKPLIFT_C_ERR_ARGS;
   if (n_order > 0 && lifting_order == nullptr)
      return BKPLIFT_C_ERR_ARGS;

   BKPLift st;
   int rc = bkplift_lift(&st, coef, weight, is_at_ub, capacity, is_subcap,
         seed, n_seed, lifting_order, n_order, rhs, n);
   if (rc == BKPLIFT_OK)
      return BKPLIFT_C_OK;
   if (rc == BKPLIFT_ERR_ALLOC)
      return BKPLIFT_C_ERR_ALLOC;
   return BKPLIFT_C_ERR_ARGS;
}

extern "C" int bkplift_separate_cut(
    int n,
    const double* weight,
    const double* x,
    int capacity,
    double* coef,
    double* rhs) {
   int rc = bkplift_separate(weight, x, n, capacity, coef, rhs);
   if (rc == BKPLIFT_OK)
      return BKPLIFT_C_OK;
   if (rc == BKPLIFT_ERR_ALLOC)
      return BKPLIFT_C_ERR_ALLOC;
   if (rc == BKPLIFT_ERR_INFEAS)
      return BKPLIFT_C_ERR_INFEAS;
   return BKPLIFT_C_ERR_ARGS;
}
