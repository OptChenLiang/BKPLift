#include <BKPLiftSeed.h>
#include <cstdio>
#include <vector>

static int g_fail = 0;

static void check(bool cond, const char* msg) {
   if (!cond) {
      std::fprintf(stderr, "FAIL: %s\n", msg);
      g_fail++;
   } else {
      std::printf("OK: %s\n", msg);
   }
}

static void expect_order(
      const char* label,
      const int* order,
      int n_order,
      const int* is_at_ub,
      const std::vector<int>& expected_idx,
      const std::vector<int>& expected_ub) {
   if (expected_idx.size() != expected_ub.size()
         || static_cast<int>(expected_idx.size()) != n_order) {
      std::fprintf(stderr, "FAIL: %s size mismatch\n", label);
      g_fail++;
      return;
   }
   for (size_t i = 0; i < expected_idx.size(); i++) {
      if (order[i] != expected_idx[i] || is_at_ub[order[i]] != expected_ub[i]) {
         std::fprintf(stderr, "FAIL: %s at position %zu\n", label, i);
         g_fail++;
         return;
      }
   }
   std::printf("OK: %s\n", label);
}

int main() {
   const int n = 4;
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   double x[] = {0.6, 0.5, 0.4, 0.0};
   double coef[4];
   int is_at_ub[4];
   int seed[4];
   int order[4];
   int n_seed = 0;
   int n_order = 0;

   bool ok = bkplift_seed::kaparisSeedAndOrder(
         n, weight, x, coef, is_at_ub, seed, n_seed, order, n_order, 8);
   check(ok, "minimal cover exists");
   check(n_seed >= 2, "seed size >= 2");
   check(n_seed + n_order <= n, "partition indices");
   check(n_seed == 2 && seed[0] == 0 && seed[1] == 1, "seed is C \\ N^1");
   check(coef[0] > 0.5 && coef[1] > 0.5, "seed coefficients are 1");

   /* Step1 {2}, step2 empty, step3 {3}. */
   expect_order("kaparis lifting order", order, n_order, is_at_ub, {2, 3}, {0, 0});

   double x_nocover[] = {0.0, 0.0, 0.0, 0.0};
   double w_light[] = {1.0, 1.0, 1.0, 1.0};
   n_seed = 0;
   n_order = 0;
   ok = bkplift_seed::kaparisSeedAndOrder(
         n, w_light, x_nocover, coef, is_at_ub, seed, n_seed, order, n_order, 8);
   check(!ok, "no cover when max weight sum <= capacity");

   /* Three-phase: step1 {3}, step2 {0} down, step3 {4}. */
   const int n2 = 5;
   double w2[] = {3.0, 3.0, 3.0, 2.0, 2.0};
   double x2[] = {1.0, 0.5, 0.0, 0.5, 0.0};
   double coef2[5];
   int ub2[5];
   int seed2[5];
   int order2[5];
   int ns2 = 0;
   int no2 = 0;
   ok = bkplift_seed::kaparisSeedAndOrder(
         n2, w2, x2, coef2, ub2, seed2, ns2, order2, no2, 6);
   check(ok, "three-phase instance feasible");
   expect_order("kaparis three-phase", order2, no2, ub2, {3, 0, 4}, {0, 1, 0});

   return g_fail > 0 ? 1 : 0;
}
