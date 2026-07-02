/**
 * @file BKPLift.cpp
 * @brief 0-1 knapsack sequential lifting with optional capacity reduction.
 *
 * Derived from the DLLifting implementation (Igor Vasilyev et al.), specialized to
 * binary variables and <= knapsack rows only.
 */
#include <BKPLift.h>
#include <BKPLiftSeed.h>

#include <cstdlib>
#include <cstring>

#ifndef BKPLIFT_REDUCTION
#  ifdef BKPLIFT_ENABLE_REDUCTION
#    define BKPLIFT_REDUCTION 1
#  endif
#endif

#define BKPLIFT_INIT_DP_SIZE 5000000

static int bkplift_alloc_dp(BKPLift* st, int cap) {
   int len = cap + 2;
   if (len > BKPLIFT_INIT_DP_SIZE)
      len = BKPLIFT_INIT_DP_SIZE;
   st->dp = static_cast<double*>(std::malloc(static_cast<size_t>(len) * sizeof(double)));
   return st->dp != nullptr;
}

static void bkplift_free_dp(BKPLift* st) {
   if (st->dp != nullptr) {
      std::free(st->dp);
      st->dp = nullptr;
   }
}

static void bkplift_reset_dp(BKPLift* st) {
   for (int j = 0; j <= st->cap; j++)
      st->dp[j] = 0.0;
}

#ifdef BKPLIFT_REDUCTION
/**
 * Corollary 1 (capacity reduction): when computing lifting coefficients
 * alpha_{k+1},...,alpha_n, F_k(z) need only consider
 *   z in [(b - sum_{i=k+1}^n a_i)^+, b].
 *
 * tableleft tracks sum_{i=k+1}^n a_i over remaining up-lift variables
 * (including seed items not yet merged); m = subcap - tableleft.
 */
static double bkplift_item_length(const BKPLift* st, int idx) {
   (void)st;
   return st->weight[idx];
}

static int bkplift_reduction(const BKPLift* st, double* m_out) {
   if (!st->reduction_active)
      return 0;
   if (st->tableleft <= 0 || st->tableleft > st->subcap)
      return 0;
   /* Corollary 1: lower bound (b - sum_{i=k+1}^n a_i)^+ */
   double m = static_cast<double>(st->subcap) - st->tableleft;
   *m_out = m > 0.0 ? m : 0.0;
   return 1;
}

static double bkplift_reduction_floor(const BKPLift* st, double floor_m) {
   double rm;
   if (bkplift_reduction(st, &rm) && rm > floor_m)
      return rm;
   return floor_m;
}

static int bkplift_reduction_start(const BKPLift* st, int floor_j) {
   double rm;
   if (!bkplift_reduction(st, &rm))
      return floor_j;
   int mb = bkplift_ceil_int(rm);
   return mb > floor_j ? mb : floor_j;
}
#endif

static void bkplift_dp_add(BKPLift* st, int w, double p) {
   int c = st->cap;
   double* dp = st->dp;
   if (w <= 0)
      return;

   double m = static_cast<double>(w);
#ifdef BKPLIFT_REDUCTION
   m = bkplift_reduction_floor(st, m);
#endif
   for (int j = c; j >= static_cast<int>(m); j--) {
      if (dp[j] < dp[j - w] + p)
         dp[j] = dp[j - w] + p;
   }
}

static void bkplift_calc_subcap(BKPLift* st) {
   st->subcap = st->cap;
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (st->is_at_ub[v])
         st->subcap -= bkplift_floor_int(st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      else if (st->reduction_active)
         st->tableleft += bkplift_item_length(st, v);
#endif
   }
#ifdef BKPLIFT_REDUCTION
   if (st->reduction_active) {
      for (int i = 0; i < st->n_seed; i++)
         st->tableleft += bkplift_item_length(st, st->seed[i]);
      if (st->tableleft > st->subcap)
         st->tableleft = 0;
   }
#endif
}

static void bkplift_calc_cap(BKPLift* st) {
   st->cap = st->subcap;
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (st->is_at_ub[v])
         st->cap += bkplift_floor_int(st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      else if (st->reduction_active)
         st->tableleft += bkplift_item_length(st, v);
#endif
   }
#ifdef BKPLIFT_REDUCTION
   if (st->reduction_active) {
      for (int i = 0; i < st->n_seed; i++)
         st->tableleft += bkplift_item_length(st, st->seed[i]);
      if (st->tableleft > st->subcap)
         st->tableleft = 0;
   }
#endif
}

static double bkplift_dp_query(BKPLift* st, int cap_q) {
   if (cap_q < 0)
      return 0.0;
   if (cap_q > st->cap)
      cap_q = st->cap;
   return st->dp[cap_q];
}

static void bkplift_add_item(BKPLift* st, double p, double w) {
   if (bkplift_is_zero(p) || bkplift_is_zero(w))
      return;
   bkplift_dp_add(st, bkplift_floor_int(w), p);
}

static double bkplift_init_rhs(BKPLift* st) {
   for (int i = 0; i < st->n_seed; i++) {
      int v = st->seed[i];
      bkplift_add_item(st, st->coef[v], st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      if (st->reduction_active)
         st->tableleft -= bkplift_item_length(st, v);
#endif
   }
   return bkplift_dp_query(st, st->subcap);
}

static void bkplift_up(BKPLift* st, int idx, double* rhs) {
   double a = st->weight[idx];
   double alpha = BKPLIFT_INF;

#ifdef BKPLIFT_REDUCTION
   double rm;
   if (bkplift_reduction(st, &rm) && st->subcap - a < rm - BKPLIFT_EPS)
      alpha = 0.0;
   else
#endif
   {
      double temp = (*rhs - bkplift_dp_query(st, st->subcap - bkplift_floor_int(a)));
      if (temp < alpha)
         alpha = temp;
   }

   if (bkplift_is_zero(alpha))
      alpha = 0.0;
   st->coef[idx] = alpha;
   bkplift_add_item(st, alpha, a);
}

static void bkplift_down(BKPLift* st, int idx, double* rhs) {
   double a = st->weight[idx];
   double alpha = -BKPLIFT_INF;
   int capj = st->subcap + bkplift_floor_int(a);

#ifdef BKPLIFT_REDUCTION
   double rm;
   if (bkplift_reduction(st, &rm)) {
      if (capj < bkplift_reduction_start(st, 0))
         alpha = 0.0;
   }
#endif
   if (alpha < -BKPLIFT_INF / 2) {
      double temp = (bkplift_dp_query(st, capj) - *rhs);
      if (temp > alpha)
         alpha = temp;
   }

   st->subcap = st->subcap + bkplift_floor_int(a);
   *rhs = *rhs + alpha;
   st->coef[idx] = alpha;
   bkplift_add_item(st, alpha, a);
}

static int bkplift_sequential(BKPLift* st, double* rhs) {
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (!st->is_at_ub[v]) {
         bkplift_up(st, v, rhs);
#ifdef BKPLIFT_REDUCTION
         if (st->reduction_active)
            st->tableleft -= bkplift_item_length(st, v);
#endif
      } else {
         bkplift_down(st, v, rhs);
      }
   }
   return BKPLIFT_OK;
}

int bkplift_lift(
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
      int n) {
   if (state == nullptr || coef == nullptr || weight == nullptr || is_at_ub == nullptr
         || seed == nullptr || lifting_order == nullptr || rhs == nullptr)
      return BKPLIFT_ERR_ARGS;
   if (n <= 0 || n_seed <= 0 || capacity < 0)
      return BKPLIFT_ERR_ARGS;

   std::memset(state, 0, sizeof(*state));
   state->coef = coef;
   state->weight = const_cast<BKPLiftWeight*>(weight);
   state->is_at_ub = const_cast<int*>(is_at_ub);
   state->seed = seed;
   state->n_seed = n_seed;
   state->lifting_order = lifting_order;
   state->n_lifting_order = n_order;
   state->n = n;
   state->cap = capacity;
   state->subcap = capacity;
#ifdef BKPLIFT_REDUCTION
   state->tableleft = 0.0;
   state->reduction_active = 1;
#endif

   if (is_subcap)
      bkplift_calc_cap(state);
   else
      bkplift_calc_subcap(state);

   if (!bkplift_alloc_dp(state, state->cap))
      return BKPLIFT_ERR_ALLOC;

   clock_t t0 = clock();
   bkplift_reset_dp(state);
   state->rhs = bkplift_init_rhs(state);
   bkplift_sequential(state, &state->rhs);
   state->duration_sec = (double)(clock() - t0) / CLOCKS_PER_SEC;
   *rhs = state->rhs;

   bkplift_free_dp(state);
   return BKPLIFT_OK;
}

int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,
      double* rhs) {
   if (weight == nullptr || x == nullptr || coef == nullptr || rhs == nullptr)
      return BKPLIFT_ERR_ARGS;

   int* is_at_ub = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* seed = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* order = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   if (is_at_ub == nullptr || seed == nullptr || order == nullptr) {
      std::free(is_at_ub);
      std::free(seed);
      std::free(order);
      return BKPLIFT_ERR_ALLOC;
   }

   int n_seed = 0;
   int n_order = 0;
   bool ok = bkplift_seed::kaparisSeedAndOrder(
         n, weight, x, coef, is_at_ub, seed, n_seed, order, n_order, capacity);

   int rc = BKPLIFT_ERR_INFEAS;
   if (ok && n_seed > 0) {
      BKPLift st;
      if (bkplift_lift(&st, coef, weight, is_at_ub, capacity, 0,
               seed, n_seed, order, n_order, rhs, n) == BKPLIFT_OK)
         rc = BKPLIFT_OK;
   }

   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
   return rc;
}
