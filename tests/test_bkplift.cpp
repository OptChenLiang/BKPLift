/**
 * Unit tests: DP / DL / DP_R / DL_R agreement on 0-1 lifting.
 */
#include <BKPLift.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>

static int g_fail = 0;
static int g_pass = 0;

static int is_eq(double a, double b) {
   return std::fabs(a - b) <= BKPLIFT_EPS;
}

static void fail(const char* msg) {
   std::fprintf(stderr, "FAIL: %s\n", msg);
   g_fail++;
}

static void ok(const char* msg) {
   g_pass++;
   std::printf("OK: %s\n", msg);
}

static int coefs_match(int n, const double* a, const double* b, double rhs_a, double rhs_b) {
   if (!is_eq(rhs_a, rhs_b))
      return 0;
   for (int i = 0; i < n; i++) {
      if (!is_eq(a[i], b[i]))
         return 0;
   }
   return 1;
}

static int run_lift(const char* tag, int n, double* coef, const double* weight,
      const int* is_at_ub, int cap, int* seed, int n_seed, int* order, int n_order,
      int mode, int use_red, double* rhs_out) {
   if (bkplift_lift(nullptr, coef, weight, is_at_ub, cap, 0,
         seed, n_seed, order, n_order, rhs_out, n, mode, use_red) != BKPLIFT_OK) {
      std::fprintf(stderr, "FAIL: %s lift error\n", tag);
      g_fail++;
      return 0;
   }
   return 1;
}

static void test_four_modes_hand() {
   const int n = 3;
   double weight[] = {2.0, 3.0, 4.0};
   int is_at_ub[] = {0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs_dp = 0, rhs_dl = 0, rhs_dpr = 0, rhs_dlr = 0;
   double c_dp[] = {1, 1, 0};
   double c_dl[] = {1, 1, 0};
   double c_dpr[] = {1, 1, 0};
   double c_dlr[] = {1, 1, 0};

   run_lift("DP", n, c_dp, weight, is_at_ub, 4, seed, 2, order, 1, BKPLIFT_MODE_DP, 0, &rhs_dp);
   run_lift("DL", n, c_dl, weight, is_at_ub, 4, seed, 2, order, 1, BKPLIFT_MODE_DL, 0, &rhs_dl);
   run_lift("DP_R", n, c_dpr, weight, is_at_ub, 4, seed, 2, order, 1, BKPLIFT_MODE_DP, 1, &rhs_dpr);
   run_lift("DL_R", n, c_dlr, weight, is_at_ub, 4, seed, 2, order, 1, BKPLIFT_MODE_DL, 1, &rhs_dlr);

   if (coefs_match(n, c_dp, c_dl, rhs_dp, rhs_dl))
      ok("hand DP == DL");
   else
      fail("hand DP != DL");

   if (coefs_match(n, c_dpr, c_dlr, rhs_dpr, rhs_dlr))
      ok("hand DP_R == DL_R");
   else
      fail("hand DP_R != DL_R");
}

static void test_separate() {
   const int n = 4;
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   double x[] = {0.6, 0.5, 0.4, 0.0};
   double coef[4];
   double rhs = 0.0;

   if (bkplift_separate(weight, x, n, 8, coef, &rhs, BKPLIFT_MODE_DL, 1) != BKPLIFT_OK) {
      fail("separate cover instance");
      return;
   }

   double lhs = 0.0;
   for (int i = 0; i < n; i++)
      lhs += coef[i] * x[i];
   if (lhs > rhs + BKPLIFT_EPS)
      ok("separate produces violated cut");
   else
      fail("separate cut not violated at x");

   double x0[] = {0, 0, 0, 0};
   double w1[] = {1, 1, 1, 1};
   if (bkplift_separate(w1, x0, n, 8, coef, &rhs, BKPLIFT_MODE_DP, 1) == BKPLIFT_ERR_INFEAS)
      ok("separate rejects no-cover LP");
   else
      fail("separate should reject no-cover LP");

   const int n2 = 5;
   double w2[] = {3.0, 3.0, 3.0, 2.0, 2.0};
   double x2[] = {1.0, 0.5, 0.0, 0.5, 0.0};
   double coef2[5];
   double rhs2 = 0.0;
   if (bkplift_separate(w2, x2, n2, 6, coef2, &rhs2, BKPLIFT_MODE_DL, 1) == BKPLIFT_OK)
      ok("separate three-phase instance");
   else
      fail("separate three-phase instance");
}

static void test_random_modes(int trial) {
   int n = 5 + (trial % 6);
   double* weight = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   int* is_at_ub = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* seed = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* order = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   double* c_dp = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   double* c_dl = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));

   int cap = 0;
   for (int i = 0; i < n; i++) {
      weight[i] = 1.0 + (trial * 17 + i * 3) % 7;
      cap += static_cast<int>(weight[i]);
      is_at_ub[i] = (i % 4 == 1) ? 1 : 0;
   }
   cap = cap / 2;
   if (cap < 2)
      cap = 2;

   int n_seed = 0;
   double wsum = 0.0;
   for (int i = 0; i < n && wsum <= cap; i++) {
      seed[n_seed++] = i;
      wsum += weight[i];
   }
   if (n_seed < 2) {
      std::free(weight);
      std::free(is_at_ub);
      std::free(seed);
      std::free(order);
      std::free(c_dp);
      std::free(c_dl);
      return;
   }

   int n_order = 0;
   for (int i = 0; i < n; i++) {
      int in = 0;
      for (int j = 0; j < n_seed; j++) {
         if (seed[j] == i)
            in = 1;
      }
      if (!in)
         order[n_order++] = i;
   }

   for (int i = 0; i < n; i++) {
      c_dp[i] = 0.0;
      c_dl[i] = 0.0;
   }
   for (int i = 0; i < n_seed; i++) {
      c_dp[seed[i]] = 1.0;
      c_dl[seed[i]] = 1.0;
   }

   double rhs_dp = 0.0;
   double rhs_dl = 0.0;
   run_lift("rand", n, c_dp, weight, is_at_ub, cap, seed, n_seed, order, n_order,
         BKPLIFT_MODE_DP, 1, &rhs_dp);
   run_lift("rand", n, c_dl, weight, is_at_ub, cap, seed, n_seed, order, n_order,
         BKPLIFT_MODE_DL, 1, &rhs_dl);

   char buf[64];
   std::snprintf(buf, sizeof(buf), "random DP_R == DL_R trial %d", trial);
   if (coefs_match(n, c_dp, c_dl, rhs_dp, rhs_dl))
      ok(buf);
   else
      fail(buf);

   std::free(weight);
   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
   std::free(c_dp);
   std::free(c_dl);
}

int main() {
   test_four_modes_hand();
   test_separate();
   for (int t = 0; t < 40; t++)
      test_random_modes(t);

   std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
   return g_fail > 0 ? 1 : 0;
}
