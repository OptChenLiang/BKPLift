/**
 * @file BKPLiftSeed.h
 * @brief Seed inequality and lifting order (Kaparis & Lopes, 2008).
 *
 * For each knapsack row with LP solution x*:
 *   S_i  = { j : a_ij > 0 }
 *   N^0  = { j : x_j^* = 0 }
 *   N^1  = { j : x_j^* = 1 }
 *   C    = minimal cover, C ⊆ S_i
 *
 * Seed inequality:  sum_{j in C \ N^1} x_j <= |C| - 1  (coefficient 1).
 *
 * Lifting order:
 *   1. Up-lift   S_i \ (C ∪ N^0)
 *   2. Down-lift D = C ∩ N^1
 *   3. Up-lift   (S_i ∩ N^0) \ C
 *
 * Variables are processed in non-increasing weight order within each group.
 */
#ifndef BKPLIFT_SEED_H
#define BKPLIFT_SEED_H

#include <BKPLift.h>

#include <algorithm>
#include <vector>

namespace bkplift_seed {

inline bool inN0(double x) {
   return bkplift_is_zero(x);
}

inline bool inN1(double x) {
   return x >= 1.0 - BKPLIFT_EPS;
}

inline bool inSi(BKPLiftWeight a_ij) {
   return a_ij > BKPLIFT_EPS;
}

/** Non-increasing weight order (ties by index). */
inline void sortByWeightDesc(
      std::vector<int>& idx, const BKPLiftWeight* weight) {
   std::sort(idx.begin(), idx.end(), [&](int a, int b) {
      if (weight[a] != weight[b])
         return weight[a] > weight[b];
      return a < b;
   });
}

/**
 * Greedy + lightest-removal minimal cover on S_i (weight-only).
 * @return true if a cover exists.
 */
inline bool minimalCoverOnSi(
      const std::vector<int>& si,
      const BKPLiftWeight* weight,
      BKPLiftCap capacity,
      std::vector<char>& in_cover) {
   if (si.empty())
      return false;

   std::vector<int> dec = si;
   sortByWeightDesc(dec, weight);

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
   return cover_sum > capacity;
}

/**
 * Kaparis-Lopes seed and lifting order from an LP solution.
 *
 * @return true if a minimal cover C exists in S_i.
 */
inline bool kaparisSeedAndOrder(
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

   std::vector<int> si;
   std::vector<char> in_cover(static_cast<size_t>(n), 0);
   for (int j = 0; j < n; j++) {
      if (inSi(weight[j]))
         si.push_back(j);
   }
   if (!minimalCoverOnSi(si, weight, capacity, in_cover))
      return false;

   std::vector<int> cover;
   for (int j : si) {
      if (in_cover[static_cast<size_t>(j)])
         cover.push_back(j);
   }

   /* Seed: C \ N^1 with coefficient 1. */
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

   auto append_up = [&](const std::vector<int>& group) {
      std::vector<int> g = group;
      sortByWeightDesc(g, weight);
      for (int j : g) {
         lifting_order[n_lifting_order++] = j;
         is_at_ub[j] = 0;
      }
   };

   auto append_down = [&](const std::vector<int>& group) {
      std::vector<int> g = group;
      sortByWeightDesc(g, weight);
      for (int j : g) {
         lifting_order[n_lifting_order++] = j;
         is_at_ub[j] = 1;
      }
   };

   /* 1) Up-lift S_i \ (C ∪ N^0). */
   std::vector<int> step1;
   for (int j : si) {
      if (!in_cover[static_cast<size_t>(j)] && !inN0(x[j]))
         step1.push_back(j);
   }
   append_up(step1);

   /* 2) Down-lift D = C ∩ N^1. */
   std::vector<int> step2;
   for (int j : cover) {
      if (inN1(x[j]))
         step2.push_back(j);
   }
   append_down(step2);

   /* 3) Up-lift (S_i ∩ N^0) \ C. */
   std::vector<int> step3;
   for (int j : si) {
      if (inN0(x[j]) && !in_cover[static_cast<size_t>(j)])
         step3.push_back(j);
   }
   append_up(step3);

   return true;
}

/** @deprecated Use kaparisSeedAndOrder. */
inline bool minimalCoverFromLp(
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
   return kaparisSeedAndOrder(
         n, weight, x, coef, is_at_ub, seed, n_seed,
         lifting_order, n_lifting_order, capacity);
}

} /* namespace bkplift_seed */

#endif /* BKPLIFT_SEED_H */
