---
title: "Sparse matrix transpose: where cpot comes from"
date: 2026-11-15 21:50:00
tags: [C, data structures, sparse matrix, transpose]
categories: [C Data Structures]
---

The triple table idea is plain: a sparse matrix has few non-zero entries, so store only `(row, column, value)` and keep them sorted by row.

Transposing is the annoying part. A normal matrix transpose is `T[j][i] = M[i][j]`, two loops and done. A triple table has no `[j][i]` random access, only a run of triples sorted by row. What you want after transposing is column order — but the source is in row order, so the result comes out in column order needing a reshuffle.

## Write the dumb version first and confirm the result

Dumb approach: for each column `col` of `T`, scan the source from the start and copy every entry with `j == col`:

```c
for (int col = 1; col <= M->nu; ++col)
    for (int p = 1; p <= M->tu; ++p)
        if (M->data[p].j == col) { /* copy, transpose indices */ }
```

Complexity is `nu * tu`. The sparser the matrix, the uglier that product looks.

But the dumb version has one virtue: **it is nearly impossible to write wrong**. I used it as the reference and compared the fast version against it entry by entry.

## The fast version is "count once, then place"

The idea fits in a sentence: since the output is ordered by column, "where does the first element of column `col` go" can be computed in advance. Once you know that, every source entry knows its destination, and one pass places them all with no shifting.

`num[col]`: how many non-zeros column `col` holds.
`cpot[col]`: the index in `T` where column `col` starts.

![Xcode: the two loops of TransposeFast, and the version below that forgot ++cpot[col]](/images/c-ds/sparse-matrix-transpose/01-xcode-transpose.png)

The code:

```c
for (int t = 1; t <= M->tu; ++t) ++num[M->data[t].j];

cpot[1] = 1;
for (int col = 2; col <= M->nu; ++col)
    cpot[col] = cpot[col - 1] + num[col - 1];
```

That is a prefix sum. `cpot[col]` equals "the count of all entries in earlier columns, plus 1". Plus one because indices start at 1 — the 1-based nuisance again.

The measured table:

```
  col      1   2   3   4   5   6   7
  num      2   2   2   1   0   1   0
  cpot     1   3   5   7   8   8   9
```

Column 4 has `num = 1` and `cpot = 7`, so its single entry goes to `T[7]`. Column 5 has `num = 0` and `cpot` still 8, because it has nothing and the slot belongs to column 6.

Note `cpot[5] = cpot[6] = 8`: **an empty column makes consecutive cpot values equal**. Not a bug — no entries means no slots.

## cpot gets consumed while placing

```c
for (int p = 1; p <= M->tu; ++p) {
    int col = M->data[p].j;
    int q = cpot[col];
    T->data[q] = ...;
    ++cpot[col];          /* the important line */
}
```

Here `cpot[col]` works as a cursor: place one entry for column `col`, advance the cursor one slot, and the next entry in that column lands in the next slot. So by the end of the loop `cpot` is no longer the table it started as — it has been spent.

The textbook does not stress this, but it matters: **cpot is single-use**. Print it between the two loops and again after, and every number has changed.

## Forget that line and it fails very quietly

I commented out `++cpot[col]` and changed nothing else:

```
=== same code without ++cpot[col] ===
  T (buggy) triples:
    [1] (1,6) = 15
    [2] (0,0) = 0
    [3] (2,5) = 18
    [4] (0,0) = 0
    [5] (3,4) = 24
    [6] (0,0) = 0
    [7] (4,6) = -7
    [8] (6,3) = 14
  wrote 8 triples, only 5 slots actually hold a value
```

The same `q` gets overwritten by every entry in that column, and three slots in `T` end up empty (I zero-initialized `T`, otherwise those would be undefined). No crash, no error, `tu = 8` looks right, and **three non-zeros vanish without a trace**.

This is the most dangerous corner of sparse matrices: every index is computed, and computing one wrong does not go out of bounds, it just writes the wrong place. Out-of-bounds would be easier — `-fsanitize=address` reports it immediately.

## One run, three conclusions

![Terminal: the source triples, the num/cpot table, the transpose, and the broken result with the increment missing](/images/c-ds/sparse-matrix-transpose/02-terminal-run.png)

```
  slow vs fast: identical
  placed 8 nonzeros, 8 of them landed in a different slot index
```

`slow vs fast: identical` is an assertion-style comparison I added, checking field by field. It is now the first thing I look at after touching the code — two implementations checking each other beat my eyes on a matrix.

`8 of them landed in a different slot index` says that in the fast version **not a single entry stayed where it started**: source is row order, destination is column order, everything moves. So "fast" does not come from moving less. It comes from **knowing the destination on the first pass**, placing each entry exactly once instead of shuffling the way insertion sort would.

## Next

6.3, binary tree traversal. That one needs both recursive and non-recursive versions, which is a good excuse to reuse the hand-rolled stack from 3.3 — and to see whether swapping Hanoi's `Frame` for a tree node makes the code shorter.

---

**Reproducing it**: [sparse.c](/c-ds/sparse-matrix-transpose/sparse.c). Delete the `++cpot[col];` inside `TransposeFast` and run again to see the five surviving slots.
