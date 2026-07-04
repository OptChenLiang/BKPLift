/**
 * Separate a lifted cover cut from an LP solution (seed + lift).
 */
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 4;
   double weight[] = {5.0, 4.0, 3.0, 2.0};
   double x[] = {0.6, 0.5, 0.4, 0.0};
   double coef[4] = {0};
   double rhs = 0.0;
   const int capacity = 8;

   if (bkplift_separate(weight, x, n, capacity, coef, &rhs,
            BKPLIFT_MODE_DP, 1) != BKPLIFT_OK) {
      std::fprintf(stderr, "no violated cover found\n");
      return 1;
   }

   std::printf("Separated cut: ");
   for (int i = 0; i < n; i++) {
      if (coef[i] > BKPLIFT_EPS)
         std::printf("%.4f*x_%d + ", coef[i], i);
   }
   std::printf("<= %.4f\n", rhs);

   double lhs = 0.0;
   for (int i = 0; i < n; i++)
      lhs += coef[i] * x[i];
   std::printf("LP violation: %.6f (lhs - rhs)\n", lhs - rhs);
   return 0;
}
