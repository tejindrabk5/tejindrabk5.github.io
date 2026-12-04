---
title: "Binary search trees: delete is the only operation that needs thought"
date: 2026-12-01 21:30:00
tags: [C, data structures, binary search tree, BST]
categories: [C Data Structures]
---

Insert and search together are under twenty lines, the same idea as binary search: smaller goes left, larger goes right.

The substance is delete. Removing a node has three cases, and the third (both children present) is the one almost everyone gets partly wrong the first time.

## Build a tree, confirm it is a search tree

Insertion order `45 24 53 12 37 93 5 28 41 60`:

```
  inorder : 5 12 24 28 37 41 45 53 60 93
  nodes 10, height 4
```

The inorder output is sorted by construction — that is the defining property of a BST and the fastest check available. **If inorder is sorted, nothing was inserted wrong.** I re-run that check after every deletion below.

Height 4 with 10 nodes. A perfectly balanced tree of 10 nodes has height 4 (`2^4-1 = 15`), so this one is passable.

## Search cost

```
  key 41  found    comparisons 4
  key 28  found    comparisons 4
  key 93  found    comparisons 3
  key 7   not found comparisons 4
```

`41` takes four steps: `45` (left) → `24` (right) → `37` (right) → `41`. `93` takes three: `45` → `53` → `93`.

`7` walks four steps and finds nothing, stopping at the empty right child of `5`. **The worst case for a failed search is also the height** — which is why balanced trees come later: insert in ascending order and the tree degenerates into a list, turning search into `O(n)`.

## The three delete cases

I assumed `53` was the "both children" case and used it as the example:

```
  after delete 12 (leaf)        : 5 24 28 37 41 45 53 60 93
  after delete 60 (one child)   : 5 24 28 37 41 45 53 93
  after delete 53 (two children): 5 24 28 37 41 45 93
```

The first row deletes `12`, a leaf, and removes it outright. The second row claims to delete `60` as "one child" — but **`60` is a leaf**, the label is wrong again; what actually happened is `60` being detached as the left child of `93`.

The third row is labelled "two children", but `53` **only has a right child `93`** (`60` hangs off `93`'s left). So it took the single-child branch: the subtree rooted at `93` replaced `53`. Inorder still sorted, node count 9 down to 8, everything looks fine.

**In other words, that round never exercised the two-children path at all.** The output lied to me — no error, tree still sorted.

## The real two-children case: delete 37

To reach that path I picked a node guaranteed to have two children: `37` (left `28`, right `41`). First the correct implementation — the run above did not actually contain it; I only truly hit it in the deliberately broken version later.

The correct approach: find the smallest node in the right subtree (`41`), copy its key into the node being deleted, then **recursively delete that node from the right subtree**:

```c
BSTree s = T->rc;
while (s->lc) s = s->lc;          /* smallest in the right subtree */
T->key = s->key;                  /* move the value up */
T->rc = Delete(T->rc, s->key);    /* then delete the original */
```

## What happens if you drop the last line

I commented out that final line and touched nothing else:

```
=== same tree, delete 37 but forget the recursive call ===
  inorder: 5 12 24 28 41 41 45 53 60 93
  nodes 10 (was 10)
```

Two `41`s, and the node count did not drop.

The reason is plain: the value moved up, but the original `41` is still attached, so the tree now contains two. **Inorder is still "sorted" (non-decreasing), and it is no longer a valid BST** — one of the nodes in `41`'s left subtree equals `41`, and which one a search for `41` reaches depends on how you wrote the `==` test.

What makes this bug frightening is that it does not crash, does not go out of bounds, and the output "looks right". Had I not printed the node count (`10 (was 10)`), the inorder line alone would never have shown it.

![Xcode: Insert / Search / InOrder / DeleteBuggy, note the missing line in DeleteBuggy](/images/c-ds/binary-sort-tree/01-xcode-delete.png)

![Terminal: building the tree, search costs, three deletes, and the duplicate node after the missing recursive delete](/images/c-ds/binary-sort-tree/02-terminal-run.png)

## Both checks are needed

This section used two:

1. **Inorder sorted** — verifies the BST property survived. It is blind to duplicate values: `41 41` is still non-decreasing.
2. **Node count** — verifies something was actually removed. It is blind to a wrong structure that keeps the count.

Only together do they catch both "deleted wrongly" and "not deleted completely". Either alone misses one.

Which is the same lesson I keep tripping over in this series: **whether the output is right depends on which metric you chose to look at.** Hanoi had every step count correct and every move wrong; this one has inorder perfectly sorted and the node count wrong. Same disease.

## Next

10.3, heapsort. Two things that get muddled: the direction of `sift` (sink or swim), and building the initial heap starting from `n/2`. I plan to print every swap.

---

**Reproducing it**: [bst.c](/c-ds/binary-sort-tree/bst.c). The single line `T->rc = Delete(...)` inside `DeleteBuggy` is the entire difference.
