#include <BKPLift.h>
#include <stdio.h>

int main(void) {
   const int n = 3;
   double coef[] = {1.0, 1.0, 0.0};
   const double weight[] = {2.0, 3.0, 4.0};
   const int is_at_ub[] = {0, 0, 0};
   int seed[] = {0, 1};
   int order[] = {2};
   double rhs = 0.0;

   if (bkplift_lift_cover(n, coef, weight, is_at_ub, 4, 0,
            seed, 2, order, 1, &rhs, BKPLIFT_C_MODE_DL, 1) != BKPLIFT_C_OK) {
      fprintf(stderr, "bkplift_lift_cover failed\n");
      return 1;
   }

   printf("C API cut rhs = %.4f\n", rhs);
   return 0;
}
