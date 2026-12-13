---
title: "5.1 Sequential representation of arrays: 36 cells squeezed into 21 and 16, with every index still correct"
date: 2026-12-14 06:40:00
tags: [C, data structures, arrays, matrix compression, textbook]
categories: [C Data Structures]
---

Section 5.1 covers the definition and sequential representation of arrays; 5.3 covers compressed storage. The textbook hands you a set of `loc(i,j)` formulas: `i(i-1)/2 + j` for a symmetric matrix, `2i + j - 3` for tridiagonal.

**Copying a formula takes ten seconds. Using it correctly is a separate skill.** Every formula here shares a property: shift an index by one, or get a constant wrong, and the program does not crash and does not go out of bounds — it just reads back the value from the neighbouring cell.

Which leaves one way to verify: build two 6×6 matrices, one full symmetric matrix and one tridiagonal matrix with zeros outside the band, compress each, then pull all 36 positions back out and compare cell by cell.

## Two formulas, each with a trap

```c
/* 对称：只存下三角，1-based */
static int sym_k(int i, int j) { if (i < j) { int t = i; i = j; j = t; } return i * (i - 1) / 2 + j - 1; }
/* 三对角：k = 2i + j - 3 */
static int tri_k(int i, int j) { return 2 * i + j - 3; }
```

The swap in `sym_k` is not optional. **Only the lower triangle is stored, so an upper-triangle element simply does not exist**; fetching `a[1][4]` has to become `a[4][1]` before the lower triangle can answer. The textbook formula assumes `i >= j` and never mentions that you are the one who must guarantee it.

Skip the swap and `a[1][4]` gives `k = 1×0/2 + 4 - 1 = 3`, while `k = 3` in the lower triangle is `a[3][1]`. **You get the value from a different position: no compile error, no out-of-bounds access, no crash. Just wrong.** This is close to invisible in code review, because the line looks exactly like the formula it was copied from.

The `-3` in `tri_k` is also derived rather than memorised. Row 1 holds only two elements (`a[1][1]`, `a[1][2]`, since row 0 does not exist), so `2×1+1-3 = 0` is `a[1][1]`, `2×1+2-3 = 1` is `a[1][2]`, and row 2 starts at `2×2+1-3 = 2`. **Write `-2` and everything shifts one slot; write `-4` and `k` starts at -1 and writes out of bounds.**

## The measurement: all 36 positions checked

```
N=6
普通二维数组 36 个格子；对称只存下三角 21 个；三对角只存三条带 16 个

对称矩阵 36 个元素，错 0 处；三对角矩阵 36 个元素，错 0 处
```

36 into 21 is 42% saved; 36 into 16 is 56%. `n(n+1)/2 = 21` and `3n-2 = 16` match the book exactly — **but matching the book is not the goal; the goal is "compress, decompress, 36 positions, zero errors".**

The tridiagonal table prints exactly sixteen values, not one `-1` left:

```
35 51 31 21 60 46 95 17 16 98 73 53 36 76 72 47
```

I initialised all sixteen slots to `-1` and printed them after compression. **Not a single `-1` survives, which means `3n-2` is not an upper bound but an exact count** — a tridiagonal matrix has precisely `3n-2` non-zero elements.

I had memorised that number for years. Seeing all sixteen slots filled is what made it real. **"Upper bound" and "exact count" look identical in a formula and behave completely differently in memory.**

![Source in the terminal: the two index formulas and the two compressions](/images/c-ds/array-sequential-representation/01-terminal-code.png)

![Running it: 36 positions checked one by one, zero errors](/images/c-ds/array-sequential-representation/02-terminal-run.png)

## A self-deception while generating test data

My first version took a shortcut and built only one matrix: symmetric, and also zeroed wherever `|i-j| > 1`. Both compressions reported zero errors, which looked like success.

**The tridiagonal check was meaningless.** With zeros outside the band, compressed or not, right formula or wrong, every value comes back as zero — **I had erased the very thing I was trying to verify.** A sampled print showed a screen full of zeros (`a[1][3]=0`, `a[1][5]=0`, …) and I read it as "nice and tidy data".

Splitting it into two datasets is what produced information: the symmetric matrix stays full, random values across all 36 cells; the tridiagonal matrix is built separately and only then zeroed.

**The thing to fear when writing tests is docile data. A passing test does not mean the code is right; it may mean the data had no power to expose a mistake.** The check is simple: **break the line on purpose — does the test go red?** If not, the test is decoration.

## How the saving scales with n

The compression ratio is not a constant:

| n | Dense n² | Symmetric n(n+1)/2 | Ratio | Tridiagonal 3n-2 | Ratio |
|---|---|---|---|---|---|
| 6 | 36 | 21 | 58% | 16 | 44% |
| 100 | 10,000 | 5,050 | 50.5% | 298 | 3.0% |
| 1,000 | 1,000,000 | 500,500 | 50.05% | 2,998 | 0.3% |

**Symmetric compression is capped at 50%** — the lower triangle is always half, by geometry, and no amount of cleverness changes it.

**Tridiagonal compression approaches 100%**, because it holds `O(n)` non-zeros against `O(n²)` for the dense case, so `3n/n² = 3/n` falls toward zero. **The lesson in that curve: the payoff depends on sparsity, not on matrix size.** Extremely sparse (tridiagonal, banded, triangular) is nearly free to compress; merely a bit sparse (10% random zeros) is not worth the code.

## 1-based formulas, 0-based arrays

The textbook is entirely 1-based; C arrays are 0-based. My approach is **to over-allocate by one row and one column**: `int A[N+1][N+1]`, leaving row 0 and column 0 unused.

The cost is `2N+1` wasted cells (13 here); the benefit is **copying the formulas verbatim, with no per-index subtraction**. Thirteen wasted cells on a 6×6 matrix is nothing; on 1000×1000 it is 2 MB, and then you either rewrite the formulas or accept the waste.

**Over-allocating so the formulas can be copied unchanged is a genuinely useful compromise**, especially when porting textbook formulas into real code: **changing a formula is far more dangerous than changing an array size.** A wrong formula fails silently; an oversized array just uses a little more memory.

## What I took away

**1. Symmetric compression must swap `i` and `j` first.** The formula assumes `i >= j` and stores only the lower triangle. `a[1][4]` has to become `a[4][1]` — **otherwise `k = 3` points at `a[3][1]` and you read a different element**, in bounds, no error, simply wrong.

**2. Derive the constant term yourself.** The `-3` in `k = 2i + j - 3` comes from row 1 having two elements. **Plug two concrete indices into any textbook formula before trusting it** — two points pin the constant down faster than reading the proof.

**3. `3n-2` is an exact count, not an upper bound.** A tridiagonal matrix has precisely that many non-zeros, and the sixteen slots end up completely full. **"All slots filled" and "probably an upper bound" are two very different levels of understanding.**

**4. Test data must not erase what you are testing.** My first version built one matrix that was both symmetric and band-zeroed, and both compressions "passed" — **while the tridiagonal check proved nothing.** One dataset verifies one property; two properties need two datasets.

**5. Compression payoff follows sparsity, not size.** Symmetric caps at 50%, tridiagonal tends to 100%, random sparsity pays almost nothing. **Compute the non-zero fraction before touching the storage layout.**

**6. For 1-based formulas on 0-based arrays, over-allocating is the cheapest safe move.** One spare row and column buys verbatim formulas at nearly zero cost on small matrices. **On large ones the choice — rewrite the formula or accept the waste — should be made before the first line of code is written.**

## Where this departs from the textbook

- `N` is 6 here against an abstract n there, so `n(n+1)/2 = 21` and `3n-2 = 16` are numbers you can count
- Indices stay 1-based to match the formulas; the array is `A[N+1][N+1]` with row 0 and column 0 unused
- Section 5.3.1 also covers upper triangular, banded and sparse triplet forms; I do only symmetric and tridiagonal — **two are enough to make the point that index formulas must be verified**
- The textbook never compresses and then decompresses cell by cell; I do, and I also check whether any slot in the compressed table went unused
