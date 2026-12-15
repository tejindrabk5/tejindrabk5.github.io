---
title: "6.4 Trees and forests: left-child right-sibling folds 3 children and 30 children into the same two pointers"
date: 2026-12-16 06:40:00
tags: [C, data structures, trees, forests, first-child next-sibling, textbook]
categories: [C Data Structures]
---

Section 6.4 covers three things: the storage representations for trees, the conversion between forests and binary trees, and tree and forest traversals.

The middle one is the easiest to skim past: **any ordered tree converts into a binary tree uniquely, and nothing is lost in the process.** On first reading it sounds like a mathematical trick — how do you fit many children into two pointers? Once you build it you see it is not compression at all, it is a **change of interpretation**: `lchild` no longer means "left child", it means "first child"; `rchild` no longer means "right child", it means "next sibling".

## A multi-way tree: 10 nodes, 9 edges

Parent array `{-1, 0, 0, 0, 1, 1, 2, 4, 4, 4}`, nodes A..J:

```
        A
      / | \
     B  C  D
    /|  |
   E F  G
  /|\
 H I J
```

Count them: A has B, C, D; B has E, F; C has G; E has H, I, J. Leaves are D, F, G, H, I, J — six of them. Check with the general-tree leaf formula from 6.1: `n0 = 1 + n2 + 2*n3 = 1 + 1 + 2×2 = 6` (the only degree-2 node is B; the degree-3 nodes are A and E). It works.

Each node carries two pointers: `firstchild` to its first child, `nextsibling` to the next sibling.

```c
typedef struct CSNode {
    char data;
    struct CSNode *firstchild, *nextsibling;
} CSNode, *CSTree;
```

**Every node has at most one "first child" and at most one "next sibling".** Those two facts split an arbitrary number of children into two single-linked chains, so three children and thirty children both cost the same two pointers. That is the whole reason the representation loses nothing.

## Attaching the links must go backwards

```c
for (i = N - 1; i >= 0; i--) {
    if (par[i] < 0) continue;
    node[i]->nextsibling = node[par[i]]->firstchild;
    node[par[i]]->firstchild = node[i];
}
```

This is head insertion, but the loop runs backwards. **Run it forwards instead** and every new node lands at the front of the sibling list, so the children of A come out D, C, B and every traversal below gets scrambled. Running backwards is "insert at the head, but in reverse order", which restores exactly the order given by the parent array.

The trap here is not the algorithm, it is the **order dependence**: the same code with the loop direction reversed compiles without a warning, runs without an error, and only the output silently changes. Head insertion is used hundreds of times in linked lists, and this is still an easy one to miss.

## Two traversals, four lines of output

```
孩子兄弟表示后：
  A  firstchild=B  nextsibling=-
  B  firstchild=E  nextsibling=C
  C  firstchild=G  nextsibling=D
  D  firstchild=-  nextsibling=-
  E  firstchild=H  nextsibling=F
  F  firstchild=-  nextsibling=-
  G  firstchild=-  nextsibling=-
  H  firstchild=-  nextsibling=I
  I  firstchild=-  nextsibling=J
  J  firstchild=-  nextsibling=-

树的先根：ABEHIJFCGD
树的后根：HIJEFBGCDA

当二叉树看，先序：ABEHIJFCGD
当二叉树看，中序：HIJEFBGCDA
```

The four lines pair up character for character: **preorder of a tree = preorder of its binary form; postorder of a tree = inorder of its binary form.** That is structural, not coincidence:

- **Preorder** visits the root, then each subtree in turn. Binary preorder visits the root, then the left subtree (first child), then the right subtree (next sibling). The two paths coincide.
- **Postorder** finishes every subtree before visiting the root. Binary inorder visits the left subtree first — and in the binary view, a node's left subtree chains all of its children together through `nextsibling`, so "enter the left subtree" *is* "visit all the children" — then the root, then the right subtree. Same path again.

Which also explains why trees have no "inorder": a tree's children are ordered, not left-or-right, so forcing an inorder onto it gives nonsense like "visit the first child's subtree, then the root, then the older brother's subtree."

![Running it: preorder matches binary preorder, postorder matches binary inorder](/images/c-ds/trees-and-forests/02-terminal-run.png)

![The source in the terminal: first-child next-sibling representation and the four traversals](/images/c-ds/trees-and-forests/01-terminal-code.png)

## A one-glance check that a traversal is not broken

`pre_root` and `post_root` differ only in where `putchar` sits. Copy one into the other and forget to move that line and you get two identical sequences — **the kind of bug you will not catch by scanning the screen**.

The reliable check looks at the two ends: **the first character of preorder must be the root (A), the last character of postorder must be the root (A).** If the postorder line ends with anything else, you know it is wrong without reading the middle. Better still, assert that both sequences have length 10 and the same multiset of characters (each of A..J exactly once) — three assertions and a copy-paste accident cannot hide.

## Forests: treat the roots as siblings

A forest is m disjoint trees, and converting one takes a single sentence: **treat the roots as siblings.** Link the second tree's root to the first root's `nextsibling`, the third to the second, and the forest becomes one big tree, ready for left-child right-sibling conversion.

Going back from a binary tree is just as easy: **if the root has a right child, the structure is a forest (that right child is the second tree's root); if it has none, it is a single tree.** Exam questions love this one — the number of trees lives along the right chain.

Forest traversals follow: **preorder of a forest** (preorder of each tree in turn) equals the binary tree's preorder, and **inorder of a forest** (postorder of each tree in turn) equals its inorder. The second tree's root is the first root's right child once converted, so "handle them in turn" falls out along the right chain.

## Why the conversion matters in practice

The payoff shows up in 7.4: Kruskal's algorithm repeatedly merges scattered connected components, and the union-find structure it uses is literally a forest — each tree is one component, and `union` hangs one root under another. That is the same action as "treat the roots as siblings", written a different way.

The cost is equally worth stating: **finding a parent gets harder** in the first-child next-sibling representation. A child cannot reach its parent, so you can only search down from the root. Any algorithm that walks upward a lot — computing lowest common ancestors, say — needs a `parent` pointer added, which makes three pointers per node and hands back the space you saved. So "which representation is better" has no universal answer; it depends on which direction your operations travel (6.1's trade-off table is the same argument).

## What I took away

**1. Left-child right-sibling is a change of view, not compression.** Same node, same pointer: read it as "first child" and you have a multi-way tree, read it as "left child" and you have a binary tree. Structure unchanged, meaning changed — **a clean example of representation being separate from interpretation.**

**2. Preorder = preorder and postorder = inorder; derive them instead of memorising.** The derivation tracks when the root is visited: tree preorder visits root before subtrees, binary preorder visits root before left and right; tree postorder visits subtrees before root, inorder visits left before root. One derivation beats two memorisations.

**3. Head insertion in reverse is a recurring trap.** That single `i--` decides whether children keep their order. Neighbour lists, linked stacks, bucket chains — **anywhere you insert at the head and still need order, check the loop direction.**

**4. Verifying a traversal needs only the two ends.** First character of preorder = root, last character of postorder = root, plus length and character multiset: three assertions replace staring at the screen.

**5. The number of trees hides in the right chain.** Walk `nextsibling` from the root and count the steps. That property means forests barely need a separate implementation — one binary tree is enough.

**6. No representation is superior, only better aligned.** Children: first-child next-sibling. Parents: parent array. Traversal: child lists. Want both directions fast and you pay one more pointer.

## Where this departs from the textbook

- Section 6.4.1 presents parent, child-list and first-child next-sibling representations; I implemented only the last one because this section's target is the binary-tree conversion, and the trade-off was tabulated in the 6.1 post
- I build from a parent array rather than the textbook's level-by-level input, so the shape is fixed and every run prints the same thing — and so the leaf formula from 6.1 can be checked against it
- The textbook states the traversal correspondences without giving a way to verify them; I added the four self-checks (first character, last character, length, character multiset)
- Forest conversion is explained but not built in code; 6.5's union-find uses the same forest structure