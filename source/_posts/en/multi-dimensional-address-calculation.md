---
title: "5.2 Address arithmetic for multi-dimensional arrays: 24 cells, one swapped multiplier, four holes"
date: 2026-12-15 06:40:00
tags: [C, data structures, arrays, address arithmetic, row-major, textbook]
categories: [C Data Structures]
---

Section 5.2 is about how a two- or three-dimensional array fits into one-dimensional memory. The section is formula-heavy and figure-light, and it reads like something to memorise: copy down `loc(i,j) = loc(0,0) + (i*n + j) * L` and move on.

Address arithmetic deserves more respect than that, because it is one of the few things in this book that **fails silently**. Get one multiplier wrong and the program still runs — it just reads a different element. Bugs of that shape survive for months inside matrix code and surface as "the result is off by a little" or "everything came out transposed". So I built an `A[2][3][4]` array, encoded all 24 logical coordinates as a three-digit `ijk` integer, and read them back through both layouts to see what memory actually did.

```
按行优先存 24 个坐标编码，内存里 0..23 号格子依次是：
   000 001 002 003 010 011 012 013 020 021 022 023 100 101 102 103 110 111 112 113 120 121 122 123

再按行优先遍历（i→j→k），读到的就是 000 001 002…：
   000 001 002 003 010 011 012 013 020 021 022 023 100 101 102 103 110 111 112 113 120 121 122 123

逻辑顺序还是 i→j→k，但改用列优先公式定位，读到的是：
   000 012 100 112 002 020 102 120 010 022 110 122 001 013 101 113 003 021 103 121 011 023 111 123
  （000 后面跟着 012 而不是 001：k=1 被算到第 7 格去了，这就是“读错位”）
```

![The source in the terminal: row-major and column-major address formulas for a three-dimensional array](/images/c-ds/multi-dimensional-address-calculation/01-terminal-code.png)

**The third line starts with `000` and then jumps straight to `012`.** Logically the next step is `k+1`, which should be `001`; the column-major formula puts it in slot 7 instead. Not a single byte was damaged. The order in which the data is read changed entirely.

## Two formulas, one rule

```c
/* 行优先（C 语言默认）：最后一维变化最快 */
static int row_major(int i, int j, int k) { return (i * D2 + j) * D3 + k; }
/* 列优先（Fortran/MATLAB）：第一维变化最快 */
static int col_major(int i, int j, int k) { return (k * D2 + j) * D1 + i; }
```

Row-major reasoning: **finish a whole row before starting the next one.** Everything before layer `i` occupies `i * D2 * D3` elements, everything before row `j` inside that layer occupies `j * D3`, then add `k`. Collect the terms and you get `(i*D2 + j)*D3 + k`.

Column-major is the mirror image — **finish a whole column before starting the next** — so `i` varies fastest and `k` slowest: `(k*D2 + j)*D1 + i`.

**The rule worth keeping: the innermost index is multiplied by 1, and each step outward multiplies by the length of the dimension you just left.** For row-major the innermost index is `k`, so `k` has coefficient 1. For column-major it is `i`, so `i` has coefficient 1. With four dimensions, don't memorise anything: the offset of `A[i1][i2][i3][i4]` is `((i1*n2 + i2)*n3 + i3)*n4 + i4` — **left to right, multiply by the next dimension's length and add the next index.**

## Bijection check: the only proof that the formula is right

No amount of staring distinguishes `(i*D2+j)*D3+k` from `(i*D3+j)*D2+k`; swapping `D2` and `D3` looks equally plausible. I ran the wrong version to see what it costs:

```
错版 (i*D3+j)*D2+k 的结果：24 个坐标只落到 20 个不同格子
  重复：3、6、15、18 各被两个坐标争用
  空洞：10、11、22、23 四格永远读不到
```

So **8 of the 24 elements are reached incorrectly** — four collisions and four holes — and the program never complains. The correct version, run through the same check, hits `0..23` exactly once each.

```c
int seen[TOTAL] = {0}, bad = 0;
for (i = 0; i < D1; i++) for (j = 0; j < D2; j++) for (k = 0; k < D3; k++) {
    int p = row_major(i, j, k);
    if (p < 0 || p >= TOTAL || seen[p]) bad++; else seen[p] = 1;
}
for (i = 0; i < TOTAL; i++) if (!seen[i]) bad++;   /* 反向查空洞 */
```

That snippet is worth keeping as a template. **Any time you write an index-to-offset mapping, check that it is a bijection before trusting it:** every logical coordinate lands in exactly one physical cell, and every physical cell is covered. You need both directions — checking only for duplicates misses the holes, checking only for holes misses the collisions.

## Four concrete positions

```
  A[0][0][0] 行优先  0 / 列优先  0
  A[0][0][1] 行优先  1 / 列优先  6
  A[1][2][3] 行优先 23 / 列优先 23
  A[1][0][0] 行优先 12 / 列优先  1
```

Under row-major, `A[0][0][1]` sits right next to slot 0 — it *is* slot 1. Under column-major it must skip the entire `i` dimension and every preceding `j`: `(1*3+0)*2+0 = 6`. **Two cells that are logically one step apart end up five slots apart physically.**

`A[1][2][3]` is 23 under both layouts because it is the last element, and `A[0][0][0]` is 0 under both. **The first and last positions are layout-independent; only the interior reveals the layout.** Which is exactly why "the base address is correct" proves nothing at all.

## Cache behaviour: the real reason C chose row-major

An `int` takes 4 bytes, so a 64-byte cache line holds 16 of them. Row-major traversal with `for(i) for(j) for(k)` walks `k` first, and `k` is contiguous in memory, so **one cache line serves 16 consecutive accesses**. Traverse the same C array column-first and each step jumps `D2*D3 = 12` elements, 48 bytes — **practically every access opens a new cache line.**

This particular example is 24 elements, 96 bytes, two cache lines in total, so you cannot measure the effect at this size. **Never use a toy array to benchmark cache behaviour.** Take a `1024×1024` `int` matrix, swap the inner and outer loop, and the gap is 5–10x. That measurement, not tradition, is why row-major ended up in the C standard.

## The `lda` parameter when calling LAPACK

The place where people actually get hurt is not writing the formula but calling a Fortran library. LAPACK stores everything column-major and every interface takes an `lda` (leading dimension) argument. Passing a C `double A[3][4]` in means **passing it from the transposed point of view: `lda` is the row count 3, not the column count 4.** Get it wrong and nothing errors out; `dgemm` returns a result with the right shape and the wrong numbers — it behaves as if you had multiplied by a transposed matrix.

numpy is the same story from the other side: `np.asarray(a, order='F')` versus `order='C'` decides the memory layout, `a.strides` shows you which one you got, and `a.T` only swaps shape and strides — **it moves no data** — so iterating over a transposed array degrades badly. None of that is new knowledge; it is just what the two formulas in 5.2 look like in production code.

![Running it: the same memory read in two different orders](/images/c-ds/multi-dimensional-address-calculation/02-terminal-run.png)

## What I took away

**1. Row-major for C, C++ and numpy, column-major for Fortran and MATLAB, and this is one of the biggest cross-language traps there is.** Read a MATLAB `.mat` with numpy, or call LAPACK from C, and you routinely get "the numbers are all there but in the wrong places" — **the data is fine, the bytes are simply being interpreted in the other order.**

**2. Cache friendliness is why row-major won, and it is an engineering reason rather than an accident of history.** The inner loop variable has to be contiguous in memory for accesses to share a cache line; reverse the loop order and the complexity is identical while the runtime moves by an order of magnitude.

**3. Higher-dimensional address arithmetic is a recurrence, not a formula to memorise.** Offset of `A[i1]...[in]` is "multiply by the next length, add the next index", which a single `for` loop computes for any number of dimensions — **and arrays whose rank is only known at runtime can't be handled any other way.**

**4. O(1) random access depends on fixed-size, contiguous elements.** Let elements vary in size — strings, variable-length records — and you fall back to an array of pointers: `A[i]` yields a pointer, dereferencing costs another access, and **each level of indirection is another chance at a cache miss.**

**5. Verifying the bijection costs a hundred times less than reading the formula again.** Writing the mapping took thirty seconds; checking it took three lines. Without the check, the bug appears later as "close but wrong" inside a matrix product, and the search costs hours.

**6. Sparse matrices are this section's counter-example.** A `1000×1000` matrix that is 1% dense needs 4 MB row-major and about 40 KB as triples — **compressed storage in 5.3 is precisely "give up O(1) random access in exchange for space"**, and that trade only makes sense once you know exactly what random access was buying you.

## Where this departs from the textbook

- The textbook uses a two-dimensional `A[m][n]`; I use three dimensions, `A[2][3][4]`, because the nesting of multiplications only becomes visible once there is more than one layer
- The textbook's formula carries `loc(0,0,0)` and the element size `L`; I compute element offsets only, dropping the constant terms — the two differ by an affine transform, and offsets are easier to check for bijection
- The textbook never checks the mapping is a bijection; I made that the primary self-test and also ran the "D2 and D3 swapped" version to get concrete collision and hole counts
- The textbook covers only row-major; I added the column-major formula, LAPACK's `lda` and numpy's `order`, because passing matrices between languages is routine in real projects