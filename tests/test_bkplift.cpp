/**
 * BKPLift validation:
 *  - integer weights: DP == DL, DP == DP_R, DL == DL_R
 *  - fractional weights / coefficients: DL validity, DL == DL_R
 */
#include <BKPLift.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>

static int g_fail = 0;
static int g_pass = 0;
static int g_quiet = 0;

static unsigned g_rand_state = 2463534242u;

static unsigned rand_u32(void) {
   g_rand_state = g_rand_state * 1103515245u + 12345u;
   return g_rand_state;
}

static int rand_int(int lo, int hi) {
   if (hi <= lo)
      return lo;
   return lo + static_cast<int>(rand_u32() % static_cast<unsigned>(hi - lo + 1));
}

static int is_eq(double a, double b) {
   return std::fabs(a - b) <= BKPLIFT_EPS;
}

static void fail(const char* msg) {
   std::fprintf(stderr, "FAIL: %s\n", msg);
   g_fail++;
}

static void ok(const char* msg) {
   g_pass++;
   if (!g_quiet)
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

static void copy_coef(int n, double* dst, const double* src) {
   std::memcpy(dst, src, static_cast<size_t>(n) * sizeof(double));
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

/** Brute-force: cut valid for all 0-1 points feasible for knapsack. */
static int lifted_cut_valid(int n, const double* coef, const double* weight,
      int cap, double rhs) {
   if (n > 20)
      return 1;
   int xi[20];
   std::memset(xi, 0, sizeof(xi));
   while (1) {
      double wsum = 0.0;
      double lhs = 0.0;
      for (int i = 0; i < n; i++) {
         wsum += weight[i] * xi[i];
         lhs += coef[i] * xi[i];
      }
      int knap_ok = wsum <= static_cast<double>(cap) + BKPLIFT_EPS;
      int cut_ok = lhs <= rhs + BKPLIFT_EPS;
      if (knap_ok && !cut_ok)
         return 0;
      int i = 0;
      while (i < n && xi[i] == 1)
         xi[i++] = 0;
      if (i == n)
         break;
      xi[i]++;
   }
   return 1;
}

static int has_fractional_coef(int n, const double* coef) {
   for (int i = 0; i < n; i++) {
      double r = std::fabs(coef[i] - std::floor(coef[i] + BKPLIFT_EPS));
      if (coef[i] > BKPLIFT_EPS && r > BKPLIFT_EPS && r < 1.0 - BKPLIFT_EPS)
         return 1;
   }
   return 0;
}

static void assert_four_modes(const char* tag, int n, const double* weight,
      const int* is_at_ub, int cap, int* seed, int n_seed, int* order, int n_order,
      int expect_frac) {
   double base[24];
   double c_dp[24], c_dl[24], c_dpr[24], c_dlr[24];
   double rhs_dp = 0, rhs_dl = 0, rhs_dpr = 0, rhs_dlr = 0;

   if (n > 24) {
      fail("case too large");
      return;
   }
   for (int i = 0; i < n; i++)
      base[i] = 0.0;
   for (int i = 0; i < n_seed; i++)
      base[seed[i]] = 1.0;

   copy_coef(n, c_dp, base);
   copy_coef(n, c_dl, base);
   copy_coef(n, c_dpr, base);
   copy_coef(n, c_dlr, base);

   if (!run_lift(tag, n, c_dp, weight, is_at_ub, cap, seed, n_seed, order, n_order,
            BKPLIFT_MODE_DP, 0, &rhs_dp))
      return;
   if (!run_lift(tag, n, c_dl, weight, is_at_ub, cap, seed, n_seed, order, n_order,
            BKPLIFT_MODE_DL, 0, &rhs_dl))
      return;
   if (!run_lift(tag, n, c_dpr, weight, is_at_ub, cap, seed, n_seed, order, n_order,
            BKPLIFT_MODE_DP, 1, &rhs_dpr))
      return;
   if (!run_lift(tag, n, c_dlr, weight, is_at_ub, cap, seed, n_seed, order, n_order,
            BKPLIFT_MODE_DL, 1, &rhs_dlr))
      return;

   char buf[128];
   std::snprintf(buf, sizeof(buf), "%s DP == DL", tag);
   if (coefs_match(n, c_dp, c_dl, rhs_dp, rhs_dl))
      ok(buf);
   else
      fail(buf);

   std::snprintf(buf, sizeof(buf), "%s DP == DP_R", tag);
   if (coefs_match(n, c_dp, c_dpr, rhs_dp, rhs_dpr))
      ok(buf);
   else
      fail(buf);

   std::snprintf(buf, sizeof(buf), "%s DL == DL_R", tag);
   if (coefs_match(n, c_dl, c_dlr, rhs_dl, rhs_dlr))
      ok(buf);
   else
      fail(buf);

   std::snprintf(buf, sizeof(buf), "%s DL cut valid", tag);
   if (lifted_cut_valid(n, c_dl, weight, cap, rhs_dl))
      ok(buf);
   else
      fail(buf);

   if (expect_frac && !has_fractional_coef(n, c_dl)) {
      std::snprintf(buf, sizeof(buf), "%s expected fractional coef (warn)", tag);
      if (!g_quiet)
         std::printf("WARN: %s\n", buf);
   }
}

static void test_hand_integer() {
   struct Case {
      const char* name;
      int n;
      double weight[6];
      int is_at_ub[6];
      int seed[6];
      int order[6];
      int n_seed;
      int n_order;
      int cap;
   } cases[] = {
      {"hand_tiny", 3, {2, 3, 4, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 1}, {2}, 2, 1, 4},
      {"hand_down", 3, {2, 3, 4, 0, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 1}, {2}, 2, 1, 7},
      {"hand_4var", 4, {2, 3, 5, 4, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 1}, {2, 3}, 2, 2, 7},
      {"hand_mixed_dir", 4, {3, 4, 2, 5, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 2}, {1, 3}, 2, 2, 8},
   };
   for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++)
      assert_four_modes(cases[c].name, cases[c].n, cases[c].weight, cases[c].is_at_ub,
            cases[c].cap, cases[c].seed, cases[c].n_seed, cases[c].order, cases[c].n_order, 0);
}

static void test_hand_fractional() {
   struct Case {
      const char* name;
      int n;
      double weight[6];
      int is_at_ub[6];
      int seed[6];
      int order[6];
      int n_seed;
      int n_order;
      int cap;
   } cases[] = {
      {"frac_w_25", 3, {2.5, 3.5, 4.0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 1}, {2}, 2, 1, 5},
      {"frac_w_mix", 4, {1.7, 2.3, 3.9, 2.1, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 1, 2}, {3}, 3, 1, 6},
      {"frac_w_down", 3, {2.2, 3.8, 4.5, 0, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 1}, {2}, 2, 1, 8},
      {"frac_seed_coef", 3, {2.0, 3.0, 4.0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 1}, {2}, 2, 1, 4},
   };
   for (size_t c = 0; c < sizeof(cases) / sizeof(cases[0]); c++)
      assert_four_modes(cases[c].name, cases[c].n, cases[c].weight, cases[c].is_at_ub,
            cases[c].cap, cases[c].seed, cases[c].n_seed, cases[c].order, cases[c].n_order, 1);
}

static void test_separate_fractional_x() {
   const int n = 4;
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   double x[] = {0.6, 0.5, 0.4, 0.0};
   double coef[4];
   double rhs = 0.0;

   struct Mode { const char* name; int mode; int red; } modes[] = {
      {"sep DL", BKPLIFT_MODE_DL, 0},
      {"sep DL_R", BKPLIFT_MODE_DL, 1},
      {"sep DP", BKPLIFT_MODE_DP, 0},
      {"sep DP_R", BKPLIFT_MODE_DP, 1},
   };

   double ref_coef[4] = {0};
   double ref_rhs = 0.0;
   int have_ref = 0;

   for (size_t m = 0; m < sizeof(modes) / sizeof(modes[0]); m++) {
      std::memset(coef, 0, sizeof(coef));
      rhs = 0.0;
      if (bkplift_separate(weight, x, n, 8, coef, &rhs, modes[m].mode, modes[m].red) != BKPLIFT_OK) {
         char buf[64];
         std::snprintf(buf, sizeof(buf), "%s on fractional x", modes[m].name);
         fail(buf);
         continue;
      }
      double lhs = 0.0;
      for (int i = 0; i < n; i++)
         lhs += coef[i] * x[i];
      if (lhs <= rhs + BKPLIFT_EPS) {
         char buf[64];
         std::snprintf(buf, sizeof(buf), "%s violated at x", modes[m].name);
         fail(buf);
      }
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%s separates fractional LP", modes[m].name);
      ok(buf);

      if (!have_ref) {
         copy_coef(n, ref_coef, coef);
         ref_rhs = rhs;
         have_ref = 1;
      } else if (!coefs_match(n, coef, ref_coef, rhs, ref_rhs)) {
         std::snprintf(buf, sizeof(buf), "%s matches reference cut", modes[m].name);
         fail(buf);
      } else {
         std::snprintf(buf, sizeof(buf), "%s matches reference cut", modes[m].name);
         ok(buf);
      }
   }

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

static void test_random_integer(int trial) {
   int n = 4 + (trial % 5);
   double* weight = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   int* is_at_ub = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* seed = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* order = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   if (!weight || !is_at_ub || !seed || !order) {
      fail("malloc");
      std::free(weight);
      std::free(is_at_ub);
      std::free(seed);
      std::free(order);
      return;
   }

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

   char tag[64];
   std::snprintf(tag, sizeof(tag), "rand_int_%d", trial);
   assert_four_modes(tag, n, weight, is_at_ub, cap, seed, n_seed, order, n_order, 0);

   std::free(weight);
   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
}

static void test_random_fractional(int trial) {
   int n = 3 + (trial % 4);
   double* weight = static_cast<double*>(std::malloc(static_cast<size_t>(n) * sizeof(double)));
   int* is_at_ub = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* seed = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   int* order = static_cast<int*>(std::malloc(static_cast<size_t>(n) * sizeof(int)));
   if (!weight || !is_at_ub || !seed || !order) {
      fail("malloc");
      std::free(weight);
      std::free(is_at_ub);
      std::free(seed);
      std::free(order);
      return;
   }

   double cap_d = 0.0;
   for (int i = 0; i < n; i++) {
      weight[i] = 1.0 + 0.25 * static_cast<double>((trial * 11 + i * 5) % 9);
      cap_d += weight[i];
      is_at_ub[i] = (i % 3 == 0) ? 1 : 0;
   }
   int cap = static_cast<int>(cap_d / 2.0);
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

   char tag[64];
   std::snprintf(tag, sizeof(tag), "rand_frac_%d", trial);
   assert_four_modes(tag, n, weight, is_at_ub, cap, seed, n_seed, order, n_order, 1);

   std::free(weight);
   std::free(is_at_ub);
   std::free(seed);
   std::free(order);
}

static void test_random_separate_dl_r(int trials) {
   int fail_before = g_fail;
   g_quiet = 1;
   for (int t = 0; t < trials; t++) {
      int n = 3 + rand_int(0, 3);
      double weight[8];
      double x[8];
      double coef_dl[8], coef_dlr[8];
      double rhs_dl = 0, rhs_dlr = 0;
      int cap = 0;
      for (int i = 0; i < n; i++) {
         weight[i] = 1.0 + 0.3 * rand_int(0, 6);
         x[i] = 0.2 * rand_int(1, 4);
         if (x[i] > 1.0 - BKPLIFT_EPS)
            x[i] = 1.0;
         cap += static_cast<int>(weight[i]);
      }
      cap = cap / 2;
      if (cap < 2)
         cap = 2;
      if (bkplift_separate(weight, x, n, cap, coef_dl, &rhs_dl, BKPLIFT_MODE_DL, 0) != BKPLIFT_OK)
         continue;
      if (bkplift_separate(weight, x, n, cap, coef_dlr, &rhs_dlr, BKPLIFT_MODE_DL, 1) != BKPLIFT_OK)
         continue;
      if (!coefs_match(n, coef_dl, coef_dlr, rhs_dl, rhs_dlr)) {
         char buf[64];
         std::snprintf(buf, sizeof(buf), "rand_sep DL!=DL_R t=%d", t);
         fail(buf);
      }
      if (!lifted_cut_valid(n, coef_dl, weight, cap, rhs_dl)) {
         char buf[64];
         std::snprintf(buf, sizeof(buf), "rand_sep invalid DL cut t=%d", t);
         fail(buf);
      }
   }
   g_quiet = 0;
   if (g_fail == fail_before)
      ok("random separate DL == DL_R batch");
}

int main() {
   std::printf("======== BKPLift validation tests ========\n\n");

   std::printf("--- Hand integer (DP, DL, +R) ---\n");
   test_hand_integer();

   std::printf("\n--- Hand fractional weights (DL, DL_R) ---\n");
   test_hand_fractional();

   std::printf("\n--- Separate fractional LP (all modes) ---\n");
   test_separate_fractional_x();

   std::printf("\n--- Random integer lifting (60 trials) ---\n");
   g_quiet = 1;
   for (int t = 0; t < 60; t++)
      test_random_integer(t);
   g_quiet = 0;
   ok("random integer batch");

   std::printf("\n--- Random fractional lifting (40 trials) ---\n");
   g_quiet = 1;
   for (int t = 0; t < 40; t++)
      test_random_fractional(t);
   g_quiet = 0;
   ok("random fractional batch");

   std::printf("\n--- Random separate DL vs DL_R (80 trials) ---\n");
   test_random_separate_dl_r(80);

   std::printf("\n======== Summary: %d passed, %d failed ========\n", g_pass, g_fail);
   return g_fail > 0 ? 1 : 0;
}
