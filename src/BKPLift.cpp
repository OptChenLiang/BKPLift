/**
 * @file BKPLift.cpp
 * @brief Exact sequential lifting on binary knapsack set (DP / DL / DP_R / DL_R).
 */
#include <BKPLift.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifndef BKPLIFT_REDUCTION
#  ifdef BKPLIFT_ENABLE_REDUCTION
#    define BKPLIFT_REDUCTION 1
#  endif
#endif

#define BKPLIFT_MAX_TABLE 5000000

static inline double bkplift_abs(double a) { return std::fabs(a); }
static inline int bkplift_is_zero(double a) { return bkplift_abs(a) <= BKPLIFT_EPS; }
static inline int bkplift_is_le(double a, double b) { return a <= b + BKPLIFT_EPS; }
static inline int bkplift_is_lt(double a, double b) { return a < b - BKPLIFT_EPS; }
static inline int bkplift_is_gt(double a, double b) { return a - BKPLIFT_EPS > b; }
static inline int bkplift_floor_int(double a) { return static_cast<int>(std::floor(a + BKPLIFT_EPS)); }
static inline int bkplift_ceil_int(double a) { return static_cast<int>(std::ceil(a - BKPLIFT_EPS)); }

typedef struct LiftState {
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
   int                is_dl;
   double*            dp;
   double*            psum1;
   double*            wsum1;
   double*            psum;
   double*            wsum;
   int                n_soltable;
   int                maxsolsize;
   double             rhs;
   double             tableleft;
   int                reduction_active;
   double             duration_sec;
} LiftState;

/* ---------- seed construction (internal) ---------- */

static bool seed_build(
      int n,
      const BKPLiftWeight* weight,
      const double* x,
      BKPLiftCoef* coef,
      int* is_at_ub,
      int* seed,
      int& n_seed,
      int* lifting_order,
      int& n_lifting_order,
      BKPLiftCap capacity) {
   n_seed = 0;
   n_lifting_order = 0;
   for (int i = 0; i < n; i++) {
      coef[i] = 0.0;
      is_at_ub[i] = 0;
   }
   if (n <= 0 || capacity <= 0)
      return false;

   auto inN0 = [](double xv) { return bkplift_is_zero(xv); };
   auto inN1 = [](double xv) { return xv >= 1.0 - BKPLIFT_EPS; };
   auto inSi = [](BKPLiftWeight w) { return w > BKPLIFT_EPS; };

   std::vector<int> si;
   std::vector<char> in_cover(static_cast<size_t>(n), 0);
   for (int j = 0; j < n; j++) {
      if (inSi(weight[j]))
         si.push_back(j);
   }
   if (si.empty())
      return false;

   std::vector<int> dec = si;
   std::sort(dec.begin(), dec.end(), [&](int a, int b) {
      if (weight[a] != weight[b])
         return weight[a] > weight[b];
      return a < b;
   });

   double cover_sum = 0.0;
   for (int j : dec) {
      in_cover[static_cast<size_t>(j)] = 1;
      cover_sum += weight[j];
      if (cover_sum > capacity)
         break;
   }
   if (cover_sum <= capacity)
      return false;

   std::vector<int> cover_items;
   for (int j : si) {
      if (in_cover[static_cast<size_t>(j)])
         cover_items.push_back(j);
   }
   std::sort(cover_items.begin(), cover_items.end(),
         [&](int a, int b) { return weight[a] < weight[b]; });
   for (int j : cover_items) {
      if (cover_sum - weight[j] > capacity) {
         in_cover[static_cast<size_t>(j)] = 0;
         cover_sum -= weight[j];
      }
   }

   std::vector<int> cover;
   for (int j : si) {
      if (in_cover[static_cast<size_t>(j)])
         cover.push_back(j);
   }

   for (int j : cover) {
      if (inN1(x[j]))
         continue;
      seed[n_seed++] = j;
      coef[j] = 1.0;
   }
   if (n_seed == 0) {
      for (int j : cover) {
         seed[n_seed++] = j;
         coef[j] = 1.0;
      }
   }

   auto sort_desc = [&](std::vector<int>& g) {
      std::sort(g.begin(), g.end(), [&](int a, int b) {
         if (weight[a] != weight[b])
            return weight[a] > weight[b];
         return a < b;
      });
   };
   auto append_up = [&](const std::vector<int>& group) {
      std::vector<int> g = group;
      sort_desc(g);
      for (int j : g) {
         lifting_order[n_lifting_order++] = j;
         is_at_ub[j] = 0;
      }
   };
   auto append_down = [&](const std::vector<int>& group) {
      std::vector<int> g = group;
      sort_desc(g);
      for (int j : g) {
         lifting_order[n_lifting_order++] = j;
         is_at_ub[j] = 1;
      }
   };

   std::vector<int> step1;
   for (int j : si) {
      if (!in_cover[static_cast<size_t>(j)] && !inN0(x[j]))
         step1.push_back(j);
   }
   append_up(step1);

   std::vector<int> step2;
   for (int j : cover) {
      if (inN1(x[j]))
         step2.push_back(j);
   }
   append_down(step2);

   std::vector<int> step3;
   for (int j : si) {
      if (inN0(x[j]) && !in_cover[static_cast<size_t>(j)])
         step3.push_back(j);
   }
   append_up(step3);

   return n_seed > 0;
}

/* ---------- lifting kernel ---------- */

static int lift_alloc_tables(LiftState* st, int cap) {
   int len = cap + 2;
   if (len > BKPLIFT_MAX_TABLE)
      len = BKPLIFT_MAX_TABLE;
   st->dp = static_cast<double*>(std::malloc(static_cast<size_t>(len) * sizeof(double)));
   st->psum1 = static_cast<double*>(std::malloc(static_cast<size_t>(4 * len) * sizeof(double)));
   if (st->dp == nullptr || st->psum1 == nullptr)
      return 0;
   st->wsum1 = st->psum1 + 2 * len;
   st->psum = st->psum1;
   st->wsum = st->wsum1;
   st->maxsolsize = len;
   return 1;
}

static void lift_free_tables(LiftState* st) {
   std::free(st->dp);
   std::free(st->psum1);
   st->dp = nullptr;
   st->psum1 = st->wsum1 = st->psum = st->wsum = nullptr;
}

#ifdef BKPLIFT_REDUCTION
static double lift_item_length(const LiftState* st, int idx) {
   (void)st;
   return st->weight[idx];
}

static int lift_reduction(const LiftState* st, double* m_out) {
   if (!st->reduction_active || st->tableleft <= 0 || st->tableleft > st->subcap)
      return 0;
   double m = static_cast<double>(st->subcap) - st->tableleft;
   *m_out = m > 0.0 ? m : 0.0;
   return 1;
}

static double lift_reduction_floor(const LiftState* st, double floor_m) {
   double rm;
   if (lift_reduction(st, &rm) && rm > floor_m)
      return rm;
   return floor_m;
}

static int lift_reduction_start(const LiftState* st, int floor_j) {
   double rm;
   if (!lift_reduction(st, &rm))
      return floor_j;
   int mb = bkplift_ceil_int(rm);
   return mb > floor_j ? mb : floor_j;
}
#endif

static int lift_dl_findind(const LiftState* st, int cap_q, int begin, int end) {
   int i = begin;
   int j = end;
   if (bkplift_is_gt(st->wsum[i], static_cast<double>(cap_q)))
      return -1;
   if (bkplift_is_le(st->wsum[j], static_cast<double>(cap_q)))
      return j;
   while (i < j - 1) {
      int m = (i + j) / 2;
      if (bkplift_is_lt(static_cast<double>(cap_q), st->wsum[m]))
         j = m;
      else
         i = m;
   }
   return i;
}

static double lift_dl_query(LiftState* st, int cap_q) {
   if (cap_q < 0)
      return 0.0;
   int ind = lift_dl_findind(st, cap_q, 0, st->n_soltable - 1);
   return ind < 0 ? 0.0 : st->psum[ind];
}

static void lift_dl_mergesort(LiftState* st, double p, double w) {
   double* oldpsum = st->psum1;
   double* oldwsum = st->wsum1;
   double* newpsum = st->psum1 + st->maxsolsize;
   double* newwsum = st->wsum1 + st->maxsolsize;
   if (st->psum != st->psum1) {
      oldpsum = st->psum1 + st->maxsolsize;
      oldwsum = st->wsum1 + st->maxsolsize;
      newpsum = st->psum1;
      newwsum = st->wsum1;
   }

   int i = 0;
   int j = 0;
   int k = 0;
   newwsum[k] = oldwsum[i];
   newpsum[k] = oldpsum[i];
#ifdef BKPLIFT_REDUCTION
   double m = 0.0;
   int use_red = lift_reduction(st, &m);
#endif

   while (i < st->n_soltable && j < st->n_soltable
         && bkplift_is_le(newwsum[k], static_cast<double>(st->cap))) {
      double tmpw = oldwsum[j] + w;
      double tmpp = oldpsum[j] + p;
      if (bkplift_is_le(oldwsum[i], tmpw)) {
         if (bkplift_is_gt(oldpsum[i], newpsum[k])) {
#ifdef BKPLIFT_REDUCTION
            if (bkplift_is_gt(oldwsum[i], newwsum[k]) && (!use_red || oldwsum[i] >= m - BKPLIFT_EPS))
#else
            if (bkplift_is_gt(oldwsum[i], newwsum[k]))
#endif
            {
               k++;
               newwsum[k] = oldwsum[i];
               newpsum[k] = oldpsum[i];
            }
         }
         i++;
      } else {
         if (bkplift_is_gt(tmpp, newpsum[k])) {
#ifdef BKPLIFT_REDUCTION
            if (bkplift_is_gt(tmpw, newwsum[k]) && (!use_red || tmpw >= m - BKPLIFT_EPS))
#else
            if (bkplift_is_gt(tmpw, newwsum[k]))
#endif
            {
               k++;
               newwsum[k] = tmpw;
               newpsum[k] = tmpp;
            }
         }
         j++;
      }
   }
   while (j < st->n_soltable && bkplift_is_le(newwsum[k], static_cast<double>(st->cap))) {
      double tmpw = oldwsum[j] + w;
      double tmpp = oldpsum[j] + p;
      if (bkplift_is_gt(tmpp, newpsum[k])) {
#ifdef BKPLIFT_REDUCTION
         if (bkplift_is_gt(tmpw, newwsum[k]) && (!use_red || tmpw >= m - BKPLIFT_EPS))
#else
         if (bkplift_is_gt(tmpw, newwsum[k]))
#endif
         {
            k++;
            newwsum[k] = tmpw;
            newpsum[k] = tmpp;
         }
      }
      j++;
   }
   if (bkplift_is_gt(newwsum[k], static_cast<double>(st->cap)))
      k--;
   st->psum = newpsum;
   st->wsum = newwsum;
   st->n_soltable = k + 1;
}

static void lift_dp_add(LiftState* st, int w, double p) {
   if (w <= 0)
      return;
   double m = static_cast<double>(w);
#ifdef BKPLIFT_REDUCTION
   m = lift_reduction_floor(st, m);
#endif
   for (int j = st->cap; j >= static_cast<int>(m); j--) {
      if (st->dp[j] < st->dp[j - w] + p)
         st->dp[j] = st->dp[j - w] + p;
   }
}

static double lift_query(LiftState* st, int cap_q) {
   if (cap_q < 0)
      return 0.0;
   if (st->is_dl)
      return lift_dl_query(st, cap_q);
   if (cap_q > st->cap)
      cap_q = st->cap;
   return st->dp[cap_q];
}

static void lift_add_item(LiftState* st, double p, double w) {
   if (bkplift_is_zero(p) || bkplift_is_zero(w))
      return;
   int wi = bkplift_floor_int(w);
   if (st->is_dl)
      lift_dl_mergesort(st, p, static_cast<double>(wi));
   else
      lift_dp_add(st, wi, p);
}

static void lift_calc_subcap(LiftState* st) {
   st->subcap = st->cap;
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (st->is_at_ub[v])
         st->subcap -= bkplift_floor_int(st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      else if (st->reduction_active)
         st->tableleft += lift_item_length(st, v);
#endif
   }
#ifdef BKPLIFT_REDUCTION
   if (st->reduction_active) {
      for (int i = 0; i < st->n_seed; i++)
         st->tableleft += lift_item_length(st, st->seed[i]);
      if (st->tableleft > st->subcap)
         st->tableleft = 0;
   }
#endif
}

static void lift_calc_cap(LiftState* st) {
   st->cap = st->subcap;
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (st->is_at_ub[v])
         st->cap += bkplift_floor_int(st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      else if (st->reduction_active)
         st->tableleft += lift_item_length(st, v);
#endif
   }
#ifdef BKPLIFT_REDUCTION
   if (st->reduction_active) {
      for (int i = 0; i < st->n_seed; i++)
         st->tableleft += lift_item_length(st, st->seed[i]);
      if (st->tableleft > st->subcap)
         st->tableleft = 0;
   }
#endif
}

static double lift_init_rhs(LiftState* st) {
   for (int i = 0; i < st->n_seed; i++) {
      int v = st->seed[i];
      lift_add_item(st, st->coef[v], st->weight[v]);
#ifdef BKPLIFT_REDUCTION
      if (st->reduction_active)
         st->tableleft -= lift_item_length(st, v);
#endif
   }
   return lift_query(st, st->subcap);
}

static void lift_up(LiftState* st, int idx, double* rhs) {
   double a = st->weight[idx];
   double alpha = BKPLIFT_INF;
   int cap_q = st->subcap - bkplift_floor_int(a);
#ifdef BKPLIFT_REDUCTION
   double rm;
   if (lift_reduction(st, &rm) && st->subcap - a < rm - BKPLIFT_EPS)
      alpha = 0.0;
   else
#endif
   {
      double temp = *rhs - lift_query(st, cap_q);
      if (temp < alpha)
         alpha = temp;
   }
   if (bkplift_is_zero(alpha))
      alpha = 0.0;
   st->coef[idx] = alpha;
   lift_add_item(st, alpha, a);
}

static void lift_down(LiftState* st, int idx, double* rhs) {
   double a = st->weight[idx];
   double alpha = -BKPLIFT_INF;
   int capj = st->subcap + bkplift_floor_int(a);
#ifdef BKPLIFT_REDUCTION
   double rm;
   if (lift_reduction(st, &rm) && capj < lift_reduction_start(st, 0))
      alpha = 0.0;
#endif
   if (alpha < -BKPLIFT_INF / 2) {
      double temp = lift_query(st, capj) - *rhs;
      if (temp > alpha)
         alpha = temp;
   }
   st->subcap = capj;
   *rhs = *rhs + alpha;
   st->coef[idx] = alpha;
   lift_add_item(st, alpha, a);
}

static int lift_run_kernel(
      LiftState* st,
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
      int use_reduction) {
   if (coef == nullptr || weight == nullptr || is_at_ub == nullptr
         || seed == nullptr || lifting_order == nullptr || rhs == nullptr)
      return BKPLIFT_ERR_ARGS;
   if (n <= 0 || n_seed <= 0 || capacity < 0)
      return BKPLIFT_ERR_ARGS;
   if (mode != BKPLIFT_MODE_DP && mode != BKPLIFT_MODE_DL)
      return BKPLIFT_ERR_ARGS;

   std::memset(st, 0, sizeof(*st));
   st->coef = coef;
   st->weight = const_cast<BKPLiftWeight*>(weight);
   st->is_at_ub = const_cast<int*>(is_at_ub);
   st->seed = seed;
   st->n_seed = n_seed;
   st->lifting_order = lifting_order;
   st->n_lifting_order = n_order;
   st->n = n;
   st->cap = capacity;
   st->subcap = capacity;
   st->is_dl = (mode == BKPLIFT_MODE_DL) ? 1 : 0;
#ifdef BKPLIFT_REDUCTION
   st->reduction_active = use_reduction ? 1 : 0;
#else
   st->reduction_active = 0;
   (void)use_reduction;
#endif

   if (is_subcap)
      lift_calc_cap(st);
   else
      lift_calc_subcap(st);

   if (!lift_alloc_tables(st, st->cap))
      return BKPLIFT_ERR_ALLOC;

   st->n_soltable = 1;
   st->wsum[0] = 0.0;
   st->psum[0] = 0.0;
   for (int j = 0; j <= st->cap; j++)
      st->dp[j] = 0.0;

   clock_t t0 = clock();
   st->rhs = lift_init_rhs(st);
   for (int i = 0; i < st->n_lifting_order; i++) {
      int v = st->lifting_order[i];
      if (!st->is_at_ub[v]) {
         lift_up(st, v, &st->rhs);
#ifdef BKPLIFT_REDUCTION
         if (st->reduction_active)
            st->tableleft -= lift_item_length(st, v);
#endif
      } else {
         lift_down(st, v, &st->rhs);
      }
   }
   st->duration_sec = static_cast<double>(clock() - t0) / static_cast<double>(CLOCKS_PER_SEC);
   *rhs = st->rhs;
   lift_free_tables(st);
   return BKPLIFT_OK;
}

/* ---------- public API ---------- */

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
      int n,
      int mode,
      int use_reduction) {
   LiftState workspace;
   int rc = lift_run_kernel(&workspace, coef, weight, is_at_ub, capacity, is_subcap,
         seed, n_seed, lifting_order, n_order, rhs, n, mode, use_reduction);
   if (rc == BKPLIFT_OK && state != nullptr)
      state->duration_sec = workspace.duration_sec;
   return rc;
}

int bkplift_separate(
      const BKPLiftWeight* weight,
      const double* x,
      int n,
      BKPLiftCap capacity,
      BKPLiftCoef* coef,
      double* rhs,
      int mode,
      int use_reduction) {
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
   bool ok = seed_build(n, weight, x, coef, is_at_ub, seed, n_seed, order, n_order, capacity);

   int rc = BKPLIFT_ERR_INFEAS;
   if (ok)
      rc = bkplift_lift(nullptr, coef, weight, is_at_ub, capacity, 0,
            seed, n_seed, order, n_order, rhs, n, mode, use_reduction);

   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
   return rc;
}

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
      double* rhs,
      int mode,
      int use_reduction) {
   return bkplift_lift(nullptr, coef, weight, is_at_ub, capacity, is_subcap,
         seed, n_seed, lifting_order, n_order, rhs, n, mode, use_reduction);
}

int bkplift_separate_cut(
      int n,
      const double* weight,
      const double* x,
      int capacity,
      double* coef,
      double* rhs,
      int mode,
      int use_reduction) {
   return bkplift_separate(weight, x, n, capacity, coef, rhs, mode, use_reduction);
}
