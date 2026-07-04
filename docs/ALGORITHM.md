# Algorithm: 0-1 Sequential Lifting with Reduction Method

## Problem

Given a 0-1 knapsack row \(\sum_{j} a_{ij} x_j \le b\) and a seed cover inequality on a
minimal cover \(C\), sequential lifting produces a valid inequality
\(\sum_j \alpha_j x_j \le \beta\). Lifting is applied independently to each knapsack
constraint.

## Seed and lifting order

Given the LP optimum \(x^*\), BKPLift constructs internally:

| Set | Definition |
|-----|------------|
| \(S_i\) | \(\{ j : a_{ij} > 0 \}\) |
| \(N^0\) | \(\{ j : x_j^* = 0 \}\) |
| \(N^1\) | \(\{ j : x_j^* = 1 \}\) |
| \(C\) | Minimal cover, \(C \subseteq S_i\) |

**Lifting order:**

1. Up-lift \(S_i \setminus (C \cup N^0)\)
2. Down-lift \(C \cap N^1\)
3. Up-lift \((S_i \cap N^0) \setminus C\)

This logic is invoked inside `bkplift_separate()`; callers need not implement it separately.

## Lifting kernels (`BKPLift.cpp`)

| Variant | `mode` | `use_reduction` |
|---------|--------|-----------------|
| DP | `BKPLIFT_MODE_DP` | 0 |
| DL | `BKPLIFT_MODE_DL` | 0 |
| DP_R | `BKPLIFT_MODE_DP` | 1 |
| DL_R | `BKPLIFT_MODE_DL` | 1 |

On 0-1 instances, DP and DL produce identical lifting coefficients.

## Reduction method (Corollary 1)

When computing \(\alpha_{k+1},\ldots,\alpha_n\), the subproblem need only consider

\[
z \in \bigl[(b - \textstyle\sum_{i=k+1}^{n} a_i)^+,\; b\bigr].
\]

Let \(L\) be the total weight of remaining up-lift variables. With residual capacity \(b'\),
the lower index bound is \(m = (b' - L)^+\). Enabled when `use_reduction = 1` and
`BKPLIFT_REDUCTION=ON` at build time.
