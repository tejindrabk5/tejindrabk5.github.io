---
title: "6.7 Backtracking and tree traversal: eight queens, 92 solutions, 86.9% of attempts rejected before placement"
date: 2026-12-16 06:40:00
tags: [C, data structures, backtracking, eight queens, textbook]
categories: [C Data Structures]
---

Section 6.7 explains backtracking as a preorder traversal of a solution-space tree: each node is a partial solution, going down means making one more choice, and when a branch cannot work you step back up and try the next choice.

The idea is simple, but what "step back up" actually looks like in code only becomes clear once you write it. Eight queens is the best example: the rules fit in one sentence, the code in twenty lines, and the result — 92 solutions — can be checked against a known answer. **Only after matching a known answer do you have any right to talk about pruning efficiency.**

## What the solution-space tree looks like

Eight rows, one queen per row. Row 0 has 8 choices, row 1 has 8, and so on: an 8-ary tree of depth 8 with `8^8 = 16,777,216` leaves.

Backtracking does one thing: **while growing downward, chop off entire branches that are obviously impossible.** The chop happens *before* placing — placing in column `j` on row `k` first checks for conflicts against the previous `k-1` rows; if there is one, the branch is never expanded. The actual size of the explored tree is what the program counts as `cnt_put`.

## One line to test conflicts

```c
if (col[i] == col[k] || col[i] - col[k] == k - i || col[k] - col[i] == k - i)
    return 0;
```

The three conditions rule out the same column, the main diagonal and the anti-diagonal. Written with an absolute value it is clearer: `abs(col[i] - col[k]) == abs(k - i)` folds both diagonals into one expression so neither can be forgotten. That adds a function call, which the compiler inlines anyway.

I tried the version that checks only one direction — deleting `col[k] - col[i] == k - i`:

```
八皇后：解 2113 个，放子 85152 次，剪枝（回溯）72396 次
第一组解（每行一个 Q，列号从 0 起）： 0 1 2 3 4 5 6 7
```

The first "solution" is the entire main diagonal — eight queens in a single slanted line, a layout that should have been rejected first. The solution count jumps from 92 to 2113. Nothing crashes, nothing warns; the answers are simply all wrong. **That is what a missing condition looks like: not a random error but a systematic flood of illegal solutions.**

## Measured

```
八皇后：解 92 个，放子 15720 次，剪枝（回溯）13664 次
第一组解（每行一个 Q，列号从 0 起）： 0 4 7 5 2 6 1 3

Q.......
....Q...
.......Q
.....Q..
..Q.....
......Q.
.Q......
...Q....

剪枝比例：86.9% 的尝试在放下去之前就被否掉
```

92 is the standard answer (eight-queens was worked out by Gauss and others back in 1848). Of 15,720 attempted placements, 13,664 are rejected on the spot — **only 2,056 actually go one level deeper**.

Split 2,056 by level and the shape of the search tree becomes visible:

| Row k | Attempts | Rejected | Accepted |
|---|---|---|---|
| 0 | 8 | 0 | 8 |
| 1 | 64 | 22 | 42 |
| 2 | 336 | 196 | 140 |
| 3 | 1120 | 776 | 344 |
| 4 | 2752 | 2184 | 568 |
| 5 | 4544 | 3994 | 550 |
| 6 | 4400 | 4088 | 312 |
| 7 | 2496 | 2404 | 92 |
| Total | 15720 | 13664 | 2056 |

Three things stand out: **row 0 has no conflicts at all** (no predecessors, so all 8 pass); **acceptances peak at 568 on row 4 and then fall**, because deeper rows have fewer legal columns; and **row 7 accepts exactly 92**, since passing row 7 completes a full path and yields a solution. The first seven rows accumulate 1,964 partial solutions (8+42+140+344+568+550+312), which collapse into 92 complete ones on the last row — that is how pruning turns 16.7 million leaves into 92 answers.

From 16.7 million down to 15,720, pruning removes 99.9% of the search space. **That is the entire reason backtracking exists: brute force without pruning is unusable.**

![The source in the terminal: the conflict test and the single recursive line](/images/c-ds/backtracking-and-tree-traversal/01-terminal-code.png)

## Three fixed parts of any backtracking routine

Once eight queens is written, the skeleton of 6.7 reduces to three parts, identical in every backtracking problem:

1. **State**: `col[k]` records which column row `k` uses — a one-dimensional array is enough. Resist `int board[8][8]`: the board is 8×8, but the only thing that varies is which column each row picked, and storing more only slows down the checks.
2. **Constraint**: `ok(k)` checks only the newly placed row against all earlier rows. It never checks the whole board, because earlier rows were already checked when they were placed — **validating incrementally is exactly what makes backtracking fast.**
3. **Base case**: on `k == N`, count the solution and **return immediately**. Omit the `return` and `col[8]` writes out of bounds — the stack-allocated `sol` and `first` can be overwritten with garbage, and the printed solution count changes on every run.

## When n is not 8

Changing `#define N` runs other board sizes:

```
n=4： 解 2 个，放子 60 次，剪枝率 73.3%
n=5： 解 10 个，放子 220 次，剪枝率 75.9%
n=6： 解 4 个，放子 894 次，剪枝率 83.0%
n=7： 解 40 个，放子 3584 次，剪枝率 84.6%
n=8： 解 92 个，放子 15720 次，剪枝率 86.9%
```

The jumping numbers are not a bug — n-queens has no simple closed form, and **six solutions is fewer than ten** (n=6 versus n=5) because a larger board tightens the constraints and leaves fewer legal positions per row. Results that are not monotonic in n only convince you once you run them; they also warn against treating "bigger n means more solutions" as common sense.

![Running it: 92 solutions, 15,720 placements, an 86.9% prune rate](/images/c-ds/backtracking-and-tree-traversal/02-terminal-run.png)

## What I took away

**1. A tree is a thinking tool and need not exist in memory.** The code builds no solution-space tree — the call stack of `try_row` is the tree. Building it explicitly would mean allocating tens of millions of nodes. This is the recurring theme of the tree chapter: 6.3's recursive traversal, 6.5's union-find and 7.4's minimum spanning tree all have no explicit tree yet all use tree properties.

**2. The prune rate is the only hard number for judging a backtracking algorithm.** 86.9% rejected, 2,056 partial solutions supporting 92 answers — print those two numbers and you can answer "is this pruning doing anything". Backtracking code without counters leaves optimisation to intuition.

**3. Constraint checks must be incremental.** Re-scanning `board[8][8]` for every placement turns each check from O(k) into O(64), while the right version scans only the `k` entries of `col[0..k-1]`.

**4. A missing constraint does not crash, it just manufactures illegal solutions.** The one-directional diagonal test raised the count from 92 to 2113, and the very first "solution" was the main diagonal. **No amount of "it runs" catches this; only comparison against a known answer does.**

**5. The return in the base case is a safety line.** Count the solution on `k == N` and then fall through to `col[8]` and you corrupt other stack variables — silently, with results that differ run to run.

**6. Small n makes the point too.** Two solutions for n=4 and fewer solutions for n=6 than n=5 are more convincing than any prose.

## Where this departs from the textbook

- Section 6.7 teaches backtracking through maze solving and eight queens and stresses that it is a depth-first traversal of an implicit tree; my code builds no such tree — the recursion stack is the tree
- The textbook's approach to `ok` is to keep arrays recording occupied columns and diagonals (it gives no complete eight-queens code, only the backtracking framework); I compare row by row in O(N), which at N=8 makes no difference and is shorter to write
- I added two counters, `cnt_put` and `cnt_back`, plus a per-level table; the textbook has neither — **they are the only way to turn "how well does pruning work" into a number**
- The first solution is stored in an array and printed afterwards rather than printed during the search
- I added the n=4..8 comparison and the counter-experiment where dropping one diagonal condition raises the count to 2113