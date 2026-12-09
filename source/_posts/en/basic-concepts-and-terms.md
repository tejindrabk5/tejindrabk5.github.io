---
title: "1.2 Terms and definitions: one index formula took the program down"
date: 2026-12-10 06:20:00
tags: [C, data structures, arrays, textbook]
categories: [C Data Structures]
---

Section 1.2 is all nouns: data, data element, data item, data object, data structure, then logical structure and storage structure. Nothing but vocabulary, and it is easy to think you understood it, because each word on its own is familiar.

My way of checking was crude: take a 3x4 matrix, store it into a flat array two different ways, and see where the same `a[1][2]` lands.

## The nouns, mapped onto the program

| Term | What it is in this program |
|---|---|
| Data | the 24 integers |
| Data element | one cell's value, say `a[1][2]` |
| Data item | not subdivided further — here the smallest indivisible unit |
| Data object | those 12 elements as a whole |
| Logical structure | 3 rows, 4 columns: who is right of whom, who is below whom |
| Storage structure | how it sits in the flat array: row-major or column-major |

The logical structure is the grid in my head; the storage structure is the twelve cells in memory. The two are allowed to disagree, and that freedom is the real subject of the section.

## The two index formulas

```c
static int row_major(int i, int j) { return i * COL + j; }
static int col_major(int i, int j) { return j * ROW + i; }
```

Row-major: `i` whole rows come first, each `COL` long, then the `j`-th cell of this row.
Column-major: `j` whole columns come first, each `ROW` long, then the `i`-th cell of this column.

Note that the second formula multiplies by `ROW`, not `COL`. In column-major, the length you skip over when advancing one column is the row count. I got that wrong on the first pass.

## The version that crashed

In a hurry, I wrote `col_major` as:

```c
static int col_wrong(int i, int j) { return j * COL + i; }  /* wrong: using the column count as the row count */
```

It compiled. Zero warnings. Then:

```
$ clang -std=c99 -Wall -Wextra -o wrong wrong.c && ./wrong
Abort trap: 6
```

Not one character of output, straight to abort.

The arithmetic is not hard: `i` reaches 2, `j` reaches 3, so `j*4+i` reaches 14, and the array holds 12 cells. Writing `b[14]` is an out-of-bounds write, and macOS stack protection caught it.

What makes it insidious is that it does not always crash. Of the three out-of-range writes (`b[12]`, `b[13]`, `b[14]`) only the one landing on the guard page gets trapped; with a different array size it can silently overwrite a neighbouring variable and the output still looks plausible. I would rather it crashed.

![Terminal: cat -n over the source, both index formulas side by side](/images/c-ds/basic-concepts-and-terms/01-terminal-code.png)

## What a correct run looks like

```
element   row-major  column-major
a[0][0]          0             0
a[0][1]          1             3
a[0][2]          2             6
a[0][3]          3             9
a[1][0]          4             1
a[1][1]          5             4
a[1][2]          6             7
```
```
row-major layout:     00 01 02 03 10 11 12 13 20 21 22 23
column-major layout:  00 10 20 01 11 21 02 12 22 03 13 23

lookup (1,2): rowbuf[6]=12, colbuf[7]=12
```

The same 12: the sixth cell counting from zero in row-major, the seventh in column-major. The value never moved; the position did.

![Terminal: the actual run, showing both layouts and their indices](/images/c-ds/basic-concepts-and-terms/02-terminal-run.png)

## Why this is worth the fuss

Section 5.2 (sequential representation of arrays) and 5.3 (compressed storage of special matrices) are all variations on this formula: a symmetric matrix stores only the lower triangle, a tridiagonal matrix only three bands. Get one coefficient wrong in `loc` and you read the value of a neighbour — no crash, just wrong numbers.

No algorithm lives in this section, but the chain *logical structure -> storage structure -> index formula* starts here.

## How these terms get used later

Of the five nouns, the two that actually matter when writing code are the last two. Logical structure decides which structure you pick (list or tree); storage structure decides what your index formula looks like.

Every structure I write afterwards follows the same chain: draw the logical shape, fix the physical layout, then write the coordinate conversion between them. A tree can live in an array (6.2, sequential storage of a complete binary tree) or behind pointers (6.3, linked storage). The difference is simply whether that conversion formula still exists.

Once "write the coordinate conversion before the algorithm" becomes a habit, a good share of out-of-bounds and off-by-one bugs are visible before the program ever runs.

## Notes

**1. The multiplier in an address formula is the length being skipped, not the length of the current dimension.** Row-major skips rows, so it multiplies by the column count `COL`; column-major skips columns, so it multiplies by the row count `ROW`. Writing `j * COL + i` happened because my head said "column-major, so obviously use the column count", and that sentence is the bug. **Mnemonic: the multiplier equals how many elements you step over when you advance one cell in that dimension.**

**2. An out-of-bounds write that doesn't crash is worse than one that does.** `b[12]` landed on the guard page, macOS aborted, I learned immediately. Widen the array a little and `b[14]` may land on a neighbouring counter; the program finishes and prints something that looks correct. **That bug resurfaces weeks later as "some field mysteriously equals 12".**

**3. Any 1-D mapping needs a bijection check.** Walk every logical coordinate and confirm the physical indices cover `0..n-1` exactly once. **Surjectivity is the floor:** gaps mean the formula under-counts, repeats mean two coordinates collide. In 5.2 I caught a "looks right" bug in a 3-D array exactly this way.

**4. Logical and storage structure may differ, and that is the discipline's degree of freedom.** A 3x4 grid is two-dimensional in your head and one-dimensional in memory, with one formula translating between them. **Every advanced structure exploits that freedom**: trees stored in arrays, graphs stored in matrices, strings stored in chunks.

**5. `ROW` and `COL` belong in macros, not scattered literals.** Mine are `#define ROW 3` / `#define COL 4`, so a dimension change touches two lines. **Written as `i*4+j`, changing 3x4 into 4x3 always leaves one site unfixed.**

**6. No algorithm here, but this is the foundation of every compressed layout later on.** Symmetric matrices, tridiagonal bands, sparse triplets: **each one asks which indices can be dropped, and dropping is only safe if you know how the original index was computed.**

## Where this departs from the textbook

- The textbook derives `loc` for an abstract n-dimensional array; I use a concrete 3x4 matrix with `ROW` and `COL` as macros.
- The textbook's `loc` includes a base address `LOC(0,0)` and element size `L`; I compute only the element offset.
- `wrong.c` is a separate program built to demonstrate the `j * COL + i` mistake; the textbook has nothing like it.
