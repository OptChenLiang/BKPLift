# Algorithm: 0-1 Sequential Lifting with Reduction

This document matches the seed/lifting procedure cited from Kaparis & Lopes (2008)
and Corollary 1 (capacity reduction) in the companion paper.

## Problem

Given a 0-1 knapsack row

\[
\sum_{j \in N} a_{ij} x_j \le b,
\qquad x_j \in \{0,1\},
\]

and a seed cover inequality on a minimal cover \(C\),

\[
\sum_{j \in C} x_j \le |C| - 1,
\]

sequential lifting produces a valid inequality
\(\sum_j \alpha_j x_j \le \beta\).

Lifting is applied **independently to each knapsack constraint**.

## Seed and lifting order (Kaparis & Lopes, 2008)

Given the LP optimum \(x^*\):

| Set | Definition |
|-----|------------|
| \(S_i\) | \(\{ j : a_{ij} > 0 \}\) |
| \(N^0\) | \(\{ j : x_j^* = 0 \}\) |
| \(N^1\) | \(\{ j : x_j^* = 1 \}\) |
| \(C\) | Minimal cover, \(C \subseteq S_i\) |

**Minimal cover** (`BKPLiftSeed.h`): sort \(S_i\) by non-increasing \(a_{ij}\), greedily build a cover, then remove lightest items while the cover property holds.

**Seed inequality** implemented as coefficient 1 on \(C \setminus N^1\) (variables in \(C \cap N^1\) are down-lifted).

**Lifting order:**

1. **Up-lift** \(S_i \setminus (C \cup N^0)\)
2. **Down-lift** \(D := C \cap N^1\)
3. **Up-lift** \((S_i \cap N^0) \setminus C\)

Within each group, variables are sorted in **non-increasing weight** order.

## Sequential lifting (`BKPLift.cpp`)

0-1 knapsack DP table `dp[z]` stores the optimal lifted lhs value at knapsack capacity \(z\).

- **Up-lift** (fix \(x_j = 0\)): \(\alpha_j = \beta - dp[b' - a_j]\) (0-1).
- **Down-lift** (fix \(x_j = 1\)): \(\alpha_j = dp[b' + a_j] - \beta\); update \(\beta \leftarrow \beta + \alpha_j\).

## Capacity reduction (Corollary 1)

When computing \(\alpha_{k+1},\ldots,\alpha_n\), the subproblem \(F_k(z)\) need only consider

\[
z \in \bigl[(b - \textstyle\sum_{i=k+1}^{n} a_i)^+,\; b\bigr].
\]

Let \(L = \sum_{i=k+1}^{n} a_i\) be the total weight of **remaining up-lift variables** (including seed items not yet merged into the DP table). With residual capacity \(b'\),

\[
m = (b' - L)^+.
\]

BKPLift maintains `tableleft` \(= L\):

- Initialise from seed and all up-lift variables in the lifting sequence.
- Decrease by \(a_j\) when item \(j\) is merged into the DP table.
- Restrict DP updates and queries to indices \(z \ge m\).

Enabled when `BKPLIFT_REDUCTION` is ON (default).

## Reference

- Seed / order: Kaparis & Lopes (2008), as summarised in the paper.
- Lifting kernel: adapted from [DLLifting](../DLLifting/src/DLLifting.cpp) (0-1, \(\le\) only).
