/**
 * Unit tests for BKPLift 0-1 sequential lifting.
 */
#include <BKPLift.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int g_fail = 0;
static int g_pass = 0;

static void fail(const char* msg) {
   std::fprintf(stderr, "FAIL: %s\n", msg);
   g_fail++;
}

static void ok(const char* msg) {
   g_pass++;
   std::printf("OK: %s\n", msg);
}

static void ref_dp_add(int cap, double* dp, int w, double p) {
   for (int j = cap; j >= w; j--) {
      if (dp[j] < dp[j - w] + p)
         dp[j] = dp[j - w] + p;
   }
}

static void test_hand_case() {
   const int n = 3;
   double coef[] = {1.0, 1.0, 0.0};
   double weight[] = {2.0, 3.0, 4.0};
   int is_at_ub[] = {0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs = 0.0;

   BKPLift st;
   if (bkplift_lift(&st, coef, weight, is_at_ub, 4, 0, seed, 2, order, 1, &rhs, n)
         != BKPLIFT_OK) {
      fail("hand case lift returned error");
      return;
   }

   if (!bkplift_is_ge(coef[0], 0.0) || !bkplift_is_ge(coef[1], 0.0) || !bkplift_is_ge(coef[2], 0.0))
      fail("negative coefficient");
   else
      ok("hand case non-negative coefs");

   double dp[8];
   std::memset(dp, 0, sizeof(dp));
   ref_dp_add(7, dp, 2, coef[0]);
   ref_dp_add(7, dp, 3, coef[1]);
   ref_dp_add(7, dp, 4, coef[2]);
   double lhs = 0.0;
   for (int i = 0; i < n; i++)
      lhs += coef[i] * 1.0;
   if (lhs > rhs + BKPLIFT_EPS)
      ok("hand case cut valid at all-ones");
   else
      fail("hand case cut not valid at all-ones");
}

static void test_down_lift() {
   const int n = 3;
   double coef[] = {1.0, 0.0, 0.0};
   double weight[] = {2.0, 3.0, 4.0};
   int is_at_ub[] = {0, 1, 0};
   int seed[] = {0};
   int order[] = {1, 2};
   double rhs = 0.0;

   BKPLift st;
   if (bkplift_lift(&st, coef, weight, is_at_ub, 5, 0, seed, 1, order, 2, &rhs, n)
         != BKPLIFT_OK) {
      fail("down-lift case error");
      return;
   }
   ok("down-lift case completed");
}

static void test_random_binary(int trial) {
   int n = 5 + (trial % 6);
   double* coef = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   double* weight = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   int* is_at_ub = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* seed = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* order = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));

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
      std::free(coef);
      std::free(weight);
      std::free(is_at_ub);
      std::free(seed);
      std::free(order);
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

   for (int i = 0; i < n; i++)
      coef[i] = 0.0;
   for (int i = 0; i < n_seed; i++)
      coef[seed[i]] = 1.0;

   double rhs = 0.0;
   BKPLift st;
   int rc = bkplift_lift(&st, coef, weight, is_at_ub, cap, 0,
         seed, n_seed, order, n_order, &rhs, n);

   char buf[64];
   std::snprintf(buf, sizeof(buf), "random trial %d", trial);
   if (rc != BKPLIFT_OK)
      fail(buf);
   else
      ok(buf);

   std::free(coef);
   std::free(weight);
   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
}

int main() {
   test_hand_case();
   test_down_lift();
   for (int t = 0; t < 40; t++)
      test_random_binary(t);

   std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
   return g_fail > 0 ? 1 : 0;
}
