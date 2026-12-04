---
title: "Shortest paths: printing Dijkstra's dist array after every step"
date: 2026-11-28 20:50:00
tags: [C, data structures, graph, dijkstra]
categories: [C Data Structures]
---

Dijkstra's code is under twenty lines, but its correctness is not visible at a glance the way traversal is. So this time I did not rush to the final answer — I made it **print the entire `dist` table after each vertex is added**.

One row per step, five rows, and why the greedy choice works is on the page.

## The graph

Five vertices plus one isolated one (`v6` has no edges, there specifically to test "unreachable"):

```
  v1-v2 10    v1-v5 5    v2-v3 1
  v2-v5 2     v3-v4 4    v4-v1 7    v4-v5 6
```

Source is `v1`.

## The dist table per round

```
  init            0      10     INF       7       5     INF   S={v1 }
  add v5          0       7     INF       7       5     INF   S={v1 v5 }
  add v2          0       7       8       7       5     INF   S={v1 v2 v5 }
  add v4          0       7       8       7       5     INF   S={v1 v2 v4 v5 }
  add v3          0       7       8       7       5     INF   S={v1 v2 v3 v4 v5 }
```

Reading down:

- `init`: `dist` is just the direct edge weight from the source. `v4` is 7 (one direct edge), `v3` is `INF` (not directly connected).
- `add v5`: the smallest in the unsettled set is `v5` (5). Take it into `S`, then relax its neighbours: `v2` drops from 10 to 7 (5+2). This is the **only relaxation that actually changes anything**; the remaining rounds leave `dist` untouched.
- `add v2`: `v2`(7) and `v4`(7) are tied among the unsettled, and my scan takes the first it meets, so `v2` goes first. Relaxing through `v2` gives `v3`: `INF` to 8 (7+1).
- `add v4`: 7. Its neighbour `v3` already reads 8 and `7+4=11` is no better; `v1` and `v5` are already in `S`, skipped. **This round changes nothing.**
- `add v3`: 8. `v4` is already in `S`; its only neighbour is skipped.

After five rounds everything except `v6` is in `S`. `v6` stays `INF` and is never selected.

## Why the last two rounds do nothing

This is the part of Dijkstra most easily overlooked: **it only relaxes neighbours of the newly added vertex**, and only when `dist[best] + w < dist[i]`.

The `v4` round is wasted because both of `v4`'s edges (to `v1` at 7, to `v3` at 4) lead to vertices already settled, and the one remaining route to `v3` is worse than what is there.

So n vertices take at most n-1 rounds, each with two passes (select, relax), for `O(n^2)`. The heap optimization replaces the "find the smallest" pass with a heap, giving `O((n+m) log n)`, but that only pays off on sparse graphs — on a dense graph `n^2` and `m log n` are comparable and the heap constant is larger.

## Reconstructing paths: where I tripped myself

`path[i]` records "which vertex the shortest route to `i` came from". Reconstructing means climbing back along `path` until the source.

My first initialization was:

```c
dist[i] = W[v0][i];
path[i] = (dist[i] == INF) ? -1 : v0;
```

Looks fine: `-1` for disconnected, the source otherwise. But **the source itself also counts as "connected"** — `W[v0][v0] = 0`, not `INF` — so `path[v0]` was assigned `v0`.

Reconstructing `v1 -> v2` then produced:

```
v1 -> v2: v1 -> v1 -> v1 -> v1 -> v5 -> v2
```

`path[0] = 0` means "`v1` came from `v1`", and climbing back never reaches `-1`. I added a `top < NV` bound to keep it from writing past the array — **the version before that had no bound and simply died with `Segmentation fault: 11`**, not even printing anything.

The fix is one line:

```c
dist[v0] = 0; S[v0] = 1; path[v0] = -1;
```

With it:

```
  v1 -> v2: v1 -> v5 -> v2
  v1 -> v3: v1 -> v5 -> v2 -> v3
  v1 -> v4: v1 -> v4
  v1 -> v5: v1 -> v5
  v1 -> v6: unreachable
```

`v2`'s shortest path is not the direct 10 but the detour through `v5`, 5+2=7. Which also explains why `dist[v2]` changed in the `add v5` round — on the first run I assumed I had a bug, because `v1-v2` has an edge and yet `dist` got smaller.

## Two hand checks

```
  v1-v4: direct 7, or v1-v2-v3-v4 = 10+1+4 = 15   -> got 7
  v1-v3: v1-v5-v2-v3 = 5+2+1 = 8, or v1-v2-v3 = 11 -> got 8
```

Those two rows are not filler. `v1-v4` has a direct edge, so it checks whether the direct weight is taken as-is; `v1-v3` has no direct edge and must go through two hops, which checks that accumulation is right.

![Xcode: the body of Dijkstra, note the path[v0] = -1 line](/images/c-ds/shortest-path-dijkstra/01-xcode-dijkstra.png)

![Terminal: the per-round dist table, the S set, five paths, and the hand checks](/images/c-ds/shortest-path-dijkstra/02-terminal-run.png)

## About `INF`

I used `#define INF 0x7fffffff`, the largest `int`. People ask whether `dist[best] + w` overflows — in theory yes, in practice no, because `best` is only chosen among vertices that are unsettled and have `dist < INF`, so `dist[best]` is finite and adding an edge weight stays in the tens of thousands.

But if you simplify that `dist[i] < bestd` check into `<=`, or let `INF` into the "candidate" set, then `INF + 7` goes negative and gets taken as "a shorter route". **That is the only dangerous thing about `INF`: it is not infinity, just a large number.**

So either make `INF` large enough (say `1e9`, and guarantee no path sum reaches it), or test `== INF` before any addition. I picked the former, out of laziness about adding checks everywhere.

## Next

9.2, binary search trees. That section writes insert, search and delete, and delete is the one people get wrong — removing a node with two children means substituting the smallest node of the right subtree. I plan to run the three cases (leaf, one child, two children) separately.

---

**Reproducing it**: [dijkstra.c](/c-ds/shortest-path-dijkstra/dijkstra.c). Delete the `path[v0] = -1;` line and path reconstruction spins in place.
