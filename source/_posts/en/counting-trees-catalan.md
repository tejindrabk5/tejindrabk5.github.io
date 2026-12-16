---
title: "6.8 Counting binary trees: miss the empty subtree and 14 shapes drop to 9; the pure left chain prints last"
date: 2026-12-17 06:40:00
tags: [C, data structures, binary trees, Catalan numbers, counting, textbook]
categories: [C Data Structures]
---

Section 6.8 closes the tree chapter and answers exactly one question: **how many distinct shapes can a binary tree with n nodes take?** The answer is the n-th Catalan number:

`C_n = Σ(i=0..n-1) C_i · C_{n-1-i} = C(2n, n) / (n + 1)`

The textbook spends half a page on the formula, but the word "shape" stays fuzzy until you print the shapes out. I wrote an enumerator that dumps every shape of a 4-node binary tree as a parenthesised string, and only then did the count make sense: a shape says nothing about stored values, only which child is the left one and which is the right one.

## Recurrence and closed form must agree first

```
递推 C(n) = Σ C(i)·C(n-1-i)：
  1 1 2 5 14 42 132 429 1430

公式 C(2n,n)/(n+1)：n=4 → 70/5 = 14
```

Four nodes give 14 shapes, five give 42, six give 132. The array is declared `cat[13]`, though the loop only goes to n = 8 (1430); slots 0..12 are all there, and C_10 = 16796 and C_12 = 208012 both fit in a long. Nobody would print two hundred thousand lines to a terminal anyway.

The recurrence is easy to picture: the root takes one node, and the remaining n−1 nodes go to the left and right subtrees. Let the left take i nodes and the right take n−1−i; i runs from 0 to n−1, giving n ways to split. For each split the number of shapes is the product of the two subtree counts, and the sum is the total. **Note that i starts at 0** — the left subtree may hold zero nodes, meaning "right child only". That sounds obvious, and it is exactly where my first attempt went wrong.

For the closed form `C(2n,n)/(n+1)`: at n = 4, `C(8,4) = 70`, and 70 / 5 = 14. The helper `binom` computes it iteratively as `r = r*(n-k+i)/i`. After step i the running value is exactly `C(n-k+i, i)`, so the division is exact at every step and there is no risk of overflow or lost precision from multiplying everything first. At n = 12, `C(24,12) = 2704156`, divided by 13 gives 208012 — comfortably inside a long.

## Enumeration: what the 14 shapes look like

```
枚举 4 个结点的全部 14 种形态（* 是叶子，空括号代表空子树）：
  (,(,(,*)))
  (,(,(*,)))
  (,(*,*))
  (,((,*),))
  (,((*,),))
  (*,(,*))
  (*,(*,))
  ((,*),*)
  ((*,),*)
  ((,(,*)),)
  ((,(*,)),)
  ((*,*),)
  (((,*),),)
  (((*,),),)
```

The notation is `(left,right)`: `*` is a leaf and an empty string is an empty subtree. So a line beginning with `(,` has no left child, and a line ending in `,)` has no right child. The loop runs `L` from 0 up to `n-1`, so **shapes with an empty left subtree come first and the largest left subtree comes last**:

- Line 1, `(,(,(,*)))`: the root has no left child, its right child has no left child, and so on — a **pure right chain**
- The last line, `(((*,),),)`: every node has only a left child — a **pure left chain**
- The twelve in between are the mixed shapes

(I had the two lines swapped in my first draft of these notes. Splitting the strings on `(left,right)` one bracket at a time settled it: the comma comes first only when the left side is empty.)

Sorting the 14 shapes by structure turns up more than the bare count:

- **Leaf count**: 8 shapes have one leaf, 6 have two. One leaf means all three internal nodes have exactly one child, and each node independently chooses left or right, so `2³ = 8` — the two pure chains are just two of those eight. Two leaves matches the identity `n0 = n2 + 1` from 6.2: with n = 4, `n0 = 2, n2 = 1, n1 = 1`. Place the single binary node in one of the three internal positions and hang the single-child node off it — six ways.
- **Height**: 6 shapes have height 3 and 8 have height 4. The minimum height for four nodes is 3 (`2²-1 = 3 < 4 ≤ 2³-1 = 7`), and six shapes reach it, including the balanced "full left, single right" arrangement. The same tally for n = 3 is one shape of height 2 and four of height 3; for n = 5 it is 6 / 20 / 16 at heights 3 / 4 / 5.
- **Empty slots**: each `*` really stands for two empty child slots. Rewrite every leaf as `(,)` and each shape has exactly `n + 1 = 5` empty slots (8 child slots minus 3 edges) — the string version of the statement from 6.2 that a binary linked tree with n nodes has n + 1 null pointers.

That is what "shape" means: **nothing about stored values, only who is the left child and who is the right child.** It is also why the claim in 6.3 holds — preorder plus inorder uniquely determines a binary tree, because preorder pins the root and inorder splits left from right, and together they nail down one shape.

![The source in the terminal: string-concatenation enumeration](/images/c-ds/counting-trees-catalan/01-terminal-code.png)

![Running it: all 14 shapes printed and checked against the recurrence](/images/c-ds/counting-trees-catalan/02-terminal-run.png)

## The batch I dropped: 14 shapes become 9

In the first version the loop insisted on a non-empty left subtree:

```c
for (i = 0; i < n - 1; i++) {      /* 左边 i+1 个，右边 n-1-i 个 */
```

Nothing looks wrong with that line, yet the output disagreed with the recurrence: only 9 shapes came out, five short of 14.

Those five are exactly the lines starting with `(,` — an empty left subtree over a right subtree of three nodes, which gives `C_3 = 5` shapes. The arithmetic confirms it: left subtree non-empty = total − left subtree empty = `C_4 − C_3 = 14 − 5 = 9`. (Allowing only an empty left subtree would give exactly the 5, which is where the "14 becomes 5" mix-up comes from. The correct statement is "14 becomes 9, and the missing 5 all have an empty left subtree".)

Fix: let `L` run from 0 to n−1, size the right subtree as n−1−L, and handle `n == 0` (emit the empty string) and `n == 1` (emit `*`) explicitly. Then all 14 show up.

The mistake is a common one: in recursive counting, **"empty" is a boundary that has to be spelled out**. Omit it and the count quietly shrinks — by 5 at n = 4, and by 14 at n = 5 (leaving `C_5 − C_4 = 42 − 14 = 28`). The check is trivial: the enumerator's total must equal the recurrence's total; if it does not, look at the base cases first.

## A trap hiding in the output buffer

The enumerator collects shapes into `char out[64][96]`, capped at 64 entries. n = 4 fits in 14, and n = 5 (42 shapes, each under 20 characters, well inside 96) still fits — but n = 6 has 132 shapes, and `collect` would write into `out[64..131]`, stomping on whatever else lives on the stack. The program only calls it with n = 4, so the bug never fires; change one digit to 6 and it will.

Two ways out: size the array from `C_n` (allocate dynamically), or skip the array entirely and invoke a callback for each shape as it is produced. **In a recursive enumerator the part that bites is not the recurrence but the exponential growth of the output** — the Catalan numbers roughly quadruple per added node, so bumping n by 2 takes the size from 14 to 132.

## What I took away

The Catalan numbers show up in data structures with almost embarrassing frequency, and always for the same reason: **they count ways to pair n elements under a binary structure.**

| Problem | At n = 4 |
|---|---|
| Shapes of a binary tree with n nodes | 14 |
| Valid pop sequences for n pushes | 14 |
| Balanced pairings of n pairs of parentheses | 14 |
| Ways to parenthesise a product of n + 1 numbers | 14 |

They are the same object: a push is an opening bracket, a pop is a closing bracket, and a pop can never outnumber the pushes so far — the same rule as "no prefix has more closing brackets than opening ones". I also brute-forced all permutations for n = 1..5 through a stack simulator, and the valid pop-sequence counts came out `1, 2, 5, 14, 42`, matching the enumerator row for row.

Three things worth keeping:

1. **In any counting recurrence, ask whether "empty" counts.** Binary trees, forests, empty strings, empty stacks — any recursively defined family starts with `f(0) = 1`.
2. **Reconcile the enumerator against the closed form.** `C(2n,n)/(n+1)` is a ready-made checksum; if your count misses it, a boundary condition is almost always the reason.
3. **When a counting problem smells like Catalan, check that first** rather than deriving a recurrence on the spot. The flip side: if your derivation lands below the Catalan number, check for a missing empty case before anything else.

## Where this departs from the textbook

- The textbook builds toward the count via "similar" and "equivalent" binary trees and then gives the binomial closed form; I went straight to recurrence plus enumeration and turned the abstract definition into visible strings
- There is no enumerator in the textbook (printing was not practical then); the `(left,right)` notation is mine, added so the eye can compare shapes
- The textbook stops at the total C_n; I added breakdowns by leaf count and height, plus the `out[64]` capacity hazard
- The enumeration stops at n = 4 because n = 5 already takes 42 lines, n = 6 takes 132, and n = 12 takes 208012
- I corrected my own first draft, which swapped the pure left and pure right chains: the loop starts at L = 0, so the right chain comes first