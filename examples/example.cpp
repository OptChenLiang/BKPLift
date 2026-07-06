/**
 * BKPLift usage example:
 *   1. bkplift_lift    — lift with a prescribed seed and lifting order
 *   2. bkplift_separate — build seed/order from a fractional LP point, then lift
 *
 * Pure C callers may use bkplift_lift_cover / bkplift_separate_cut from BKPLift.h
 * with the same arguments; no separate .c example is needed.
 */
#include <BKPLift.h>
#include <cstdio>

static void print_cut(int n, const double* coef, double rhs) {
   std::printf("  ");
   for (int i = 0; i < n; i++) {
      if (coef[i] > BKPLIFT_EPS)
         std::printf("%.4f*x_%d + ", coef[i], i + 1);
   }
   std::printf("<= %.4f\n", rhs);
}

static int demo_lift(void) {
   const int n = 7;
   double coef[] = {1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
   double weight[] = {3.0, 4.0, 5.0, 4.0, 2.0, 3.0, 6.0};
   int is_at_ub[] = {0, 0, 0, 0, 1, 0, 1};
   int seed[] = {0, 1, 2};
   int order[] = {3, 4, 5, 6};
   double rhs = 0.0;

   BKPLift state;
   if (bkplift_lift(&state, coef, weight, is_at_ub, 10, 1,
            seed, 3, order, 4, &rhs, n, BKPLIFT_MODE_DP, 1) != BKPLIFT_OK) {
      std::fprintf(stderr, "bkplift_lift failed\n");
      return 1;
   }

   std::printf("bkplift_lift (DP_R, Wang et al. 7-var example):\n");
   print_cut(n, coef, rhs);
   std::printf("  (%.4f s)\n", state.duration_sec);
   return 0;
}

static int demo_separate(void) {
   const int n = 4;
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   double x[] = {0.6, 0.5, 0.4, 0.0};
   double coef[4] = {0};
   double rhs = 0.0;

   if (bkplift_separate(weight, x, n, 8, coef, &rhs,
            BKPLIFT_MODE_DL, 1) != BKPLIFT_OK) {
      std::fprintf(stderr, "bkplift_separate failed\n");
      return 1;
   }

   std::printf("bkplift_separate from x = (0.6, 0.5, 0.4, 0):\n");
   print_cut(n, coef, rhs);

   double lhs = 0.0;
   for (int i = 0; i < n; i++)
      lhs += coef[i] * x[i];
   std::printf("  LP violation (lhs - rhs) = %.6f\n", lhs - rhs);
   return 0;
}

int main(void) {
   if (demo_lift() != 0)
      return 1;
   std::printf("\n");
   if (demo_separate() != 0)
      return 1;
   return 0;
}
