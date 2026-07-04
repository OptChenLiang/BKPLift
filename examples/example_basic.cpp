/**
 * Lift a hand-crafted 0-1 cover inequality (DP_R by default).
 */
#include <BKPLift.h>
#include <cstdio>

int main() {
   const int n = 3;
   double coef[] = {1.0, 1.0, 0.0};
   double weight[] = {2.0, 3.0, 4.0};
   int is_at_ub[] = {0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs = 0.0;
   const int capacity = 4;

   BKPLift state;
   if (bkplift_lift(&state, coef, weight, is_at_ub, capacity, 0,
            seed, 2, order, 1, &rhs, n, BKPLIFT_MODE_DP, 1) != BKPLIFT_OK) {
      std::fprintf(stderr, "bkplift_lift failed\n");
      return 1;
   }

   std::printf("Lifted cut (DP_R): ");
   for (int i = 0; i < n; i++)
      std::printf("%.4f*x_%d + ", coef[i], i);
   std::printf("<= %.4f  (%.4f s)\n", rhs, state.duration_sec);
   return 0;
}
