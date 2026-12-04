---
title: "Binary tree traversal: why the non-recursive inorder cannot print while pushing"
date: 2026-11-18 20:20:00
tags: [C, data structures, binary tree, traversal]
categories: [C Data Structures]
---

The three recursive traversals fit in under ten lines and have nothing to explain. The real divide in this section is **turning recursion into a stack**.

I wrote the recursive versions from the textbook, then wrote a non-recursive inorder from my own understanding of what "inorder" means. The first line of output made me stare.

## Build a tree first

The input string uses preorder with `#` for empty spots: `ABD##E##CF###`. The tree that produces has preorder `ABDECF`, inorder `DBEAFC`, postorder `DEBFCA`.

Printed sideways (rotated 90 degrees, root on the left):

```
    C
        F
A
        E
    B
        D
```

`A`'s left child is `B`, whose left is `D` and right is `E`; `A`'s right child is `C`, whose right is `F`. Height 3, three leaves (`D`, `E`, `F`).

## My first version: print while pushing

The reasoning was "inorder means walking left, pushing nodes as you go", so:

```c
if (p) { st[top++] = p; OUT(p->data); p = p->lchild; }
```

The run:

```
  textbook (visit after pop)  : DBEAFC  matches recursive inorder: yes
  my first try (visit on push): ABDECF  matches preorder: yes
```

The second line is `ABDECF` — **that is the preorder**, not one character off.

The program compares with `strcmp` against the preorder string captured earlier, so that `yes` is the code's verdict, not my eyes.

The reason is simple: inorder demands left, root, right, but the order in which nodes get pushed is root, left, left's left… which is the preorder order. To get inorder, **the print has to happen on pop** — popping is the moment that says "the left subtree is done".

Corrected, it is the textbook's line:

```c
if (p) { st[top++] = p; p = p->lchild; }
else { p = st[--top]; OUT(p->data); p = p->rchild; }
```

## Why those three lines are right

I traced `p` on paper before I was willing to say I understood it:

1. `p` not null, push and go left. This is queueing up roots that have not been visited yet.
2. `p` null means the left side has run out. The top of the stack is now the root whose left subtree is finished: pop it, print it, turn to its right subtree.
3. The right subtree repeats step 1.

Step 2 is the soul of the whole thing: **the pop is exactly the moment of "left is done, my turn"**. The stack holds nodes of the form "my left child is finished, I have not been printed", which is inherently LIFO, which is exactly inorder.

The same frame becomes preorder by moving the print after the push; postorder gets much harder, because you need to know whether the right subtree has come back, and the textbook uses a `tag` for that. I skipped non-recursive postorder here — a gap left open on purpose.

![Xcode: the three recursive functions, non-recursive inorder, and the broken print-on-push version](/images/c-ds/binary-tree-traversal/01-xcode-traverse.png)

## Level order uses something else

Level order is not a stack, it is a queue. The circular queue from 3.4 drops straight in:

```c
if (T) q[rear++ % MAXN] = T;
while (front != rear) {
    BiTree p = q[front++ % MAXN];
    OUT(p->data);
    if (p->lchild) q[rear++ % MAXN] = p->lchild;
    if (p->rchild) q[rear++ % MAXN] = p->rchild;
}
```

Output `ABCDEF`.

Here I got lazy and used a fixed array as the queue without a fullness check. Six nodes fit; a thousand-node tree would overflow. Properly, this should be the 3.4 circular queue with the front/rear checks, or a linked queue — which is what the textbook does in 6.6 for Huffman.

## A full screen of output

![Terminal: building the tree, three recursive traversals, level order, leaf count and height, non-recursive inorder comparison](/images/c-ds/binary-tree-traversal/02-terminal-run.png)

A few numbers line up, which is what makes these pieces self-consistent:

- preorder starts with the root, `A`; postorder ends with the same `A`
- in `DBEAFC`, `A` sits fourth, with three left-subtree nodes before it (`D B E`) and two right-subtree nodes after (`C F`)
- three leaves and height 3, matching the drawn shape

Those checks are not there to make the output look nice. Trees are far too easy to "look right": `ABDECF` and `DBEAFC` are both six letters, and a glance will not catch the difference. Comparing against the recursive result with `strcmp` is what actually holds.

## Next

6.6, Huffman trees. That section's `Select` has to pick the two smallest from a forest, and the textbook scans an array; I want to see what the code looks like with a heap instead — which also sets up 10.3, heapsort.

---

**Reproducing it**: [bitree.c](/c-ds/binary-tree-traversal/bitree.c). Move the `OUT` line in `InOrderIter` into the push branch to reproduce "inorder becomes preorder".
