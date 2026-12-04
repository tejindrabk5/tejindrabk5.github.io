---
title: "Graph traversal: why the stack version of DFS pushes neighbours backwards"
date: 2026-11-25 21:00:00
tags: [C, data structures, graph, DFS, BFS]
categories: [C Data Structures]
---

Graph traversal code is shorter than tree traversal, but "which neighbour first" has far more freedom in a graph. A tree node has at most two children with a natural left-right order; a vertex can touch seven or eight neighbours, and where you start depends entirely on how you stored them.

This section starts with a graph of eight vertices:

```
  v1-v2  v1-v3  v2-v4  v2-v5  v3-v6  v3-v7
  v4-v8  v5-v8  v6-v8  v7-v8
```

It looks like a diamond inside a diamond: `v1` and `v8` at the two ends, four legs in between.

## Both storage forms, written out

Adjacency matrix: `M[i][j] = 1` for an edge. Eight vertices means 8×8, and the row for `v1` is `0 1 1 0 0 0 0 0`.

Adjacency list: `adj[v]` holds the neighbours, `deg[v]` the count. `v2 -> v1 v4 v5`.

The matrix's weakness is visible at a glance: eight vertices, ten edges (twenty 1s if undirected), and of the 64 cells only 20 are used. A thousand-vertex graph is a million cells even with two thousand edges. That is the textbook's "dense graphs use a matrix, sparse graphs use lists".

The strength is just as obvious: to ask whether `v1` and `v7` are connected, the matrix is one lookup `M[0][6]`; the list has to scan `v1`'s neighbours.

## Recursive DFS

```c
static void DFS_Rec(int u) {
    vis[u] = 1; Rec(name[u][1]);
    for (int v = 0; v < N; ++v)
        if (M[u][v] && !vis[v]) DFS_Rec(v);
}
```

Starting at `v1`, both `v2` and `v3` are adjacent, and `v2` comes first (smaller index), so the output is `1 2 4 8 5 6 3 7`.

That order is not something I designed. It falls out of the loop scanning neighbours in ascending order. **Change the storage and the order changes.** The same graph stored as a list with neighbours ordered `v3 v2` sends DFS down the `v3` leg first.

## Switching to a stack, the first run came out reversed

Converting the recursive version, I followed my intuition:

```c
for (int v = 0; v < N; ++v)
    if (M[u][v] && !vis[v]) st[top++] = v;
```

From `v1`, push `v2` then `v3`, then pop — `v3` comes out first. The whole route becomes:

```
DFS recursive (matrix)       12485637
DFS stack, natural push      13786524
```

`13786524` is the exact mirror of `12485637`: at every fork, recursion takes the smaller index, the stack version takes the larger.

The reason is one sentence: **a stack is last-in-first-out, so the push order and the pop order are reversed**. In recursion "try `v2` first" means "`v2` gets processed first"; on a stack "push `v2` first" means "`v2` is popped later". To make the stack version agree with recursion, push in reverse:

```c
for (int v = N - 1; v >= 0; --v)
    if (M[u][v] && !vis[v]) st[top++] = v;
```

After that it is `12485637`, identical to the recursive run.

![Xcode: building the graph, printing the matrix, recursive DFS, stack DFS](/images/c-ds/graph-traversal/01-xcode-dfs.png)

## The stack version needs one more check

```c
int u = st[--top];
if (vis[u]) continue;
```

That `continue` cannot be dropped. On push I only checked `!vis[v]`, but the same vertex can be pushed by two different parents (say `v8`, which connects to `v4`, `v5`, `v6` and `v7` — after entering through `v4`, the `v5` path had already pushed `v8` long before). On pop it has to be verified again, or the same vertex gets visited several times.

Trees do not have this problem because each node has exactly one parent. A graph has multiple entrances, so you have to pick one of "dedupe on push" or "dedupe on pop". I chose on pop — checking only on push also produces correct output, the stack just carries more junk.

## BFS is the calm one

```c
vis[0] = 1; Rec(name[0][1]); q[rear++] = 0;
while (front != rear) {
    int u = q[front++];
    for (int k = 0; k < deg[u]; ++k) { ... if (!vis[v]) { vis[v] = 1; q[rear++] = v; } }
}
```

Output `12345678`. It advances by layers: `v1`, then `v2 v3`, then `v4 v5 v6 v7`, then `v8`. **BFS order does not depend on neighbour arrangement, only on distance** — which is why it is the more stable of the two.

Note that BFS here ran on the adjacency list while DFS ran on the matrix, so the two should not be compared directly. `12345678` depends only on levels and would not change with the storage.

## A full screen of output

![Terminal: adjacency matrix, adjacency list, three DFS variants, one BFS, and their visit sequences](/images/c-ds/graph-traversal/02-terminal-run.png)

All four sequences are length 8, each vertex exactly once, no repeats and no omissions — the most basic check for traversal of a connected graph. If a number ever goes missing, the `vis` flag was almost certainly set too early or too late.

## Next

7.7, shortest paths (Dijkstra). That one maintains a `dist` array and a `path` array, and `path` is easy to misuse — I plan to print `dist` after every step so the greedy selection is visible.

---

**Reproducing it**: [graph.c](/c-ds/graph-traversal/graph.c). In `DFS_Stack`, change `v = N - 1; v >= 0` to `v = 0; v < N` to see that mirrored sequence.
