---
title: "9.3 Hash tables at load factor 0.85: 1.91 probes on success, 4.23 on failure — and deleting 68 loses 55 and 27"
date: 2026-12-19 06:40:00
tags: [C, data structures, hash table, collision resolution, textbook]
categories: [C Data Structures]
---

Section 9.3 is the most practical part of the searching chapter: how to build a hash function, how to resolve collisions, and why the load factor cannot get too large. The textbook gives formulas such as `½(1 + 1/(1-α))` for successful linear-probing search, but what I wanted to know was concrete: **with 11 keys in 13 slots, how many probes does it actually take?**

## The data

```
关键字： 19 14 23 1 68 20 84 27 55 11 10
H(key) = key % 13，装填因子 α = 11/13 = 0.85
```

I picked 13 as the table size because it is prime — taking a prime modulus helps spread keys evenly, the most basic rule of hash-function construction. The load factor `α = 0.85` is deliberately high: a sparse table hides the differences between collision strategies.

## Linear probing: the insert trace

```
线性探测插入过程：
  19 → H= 6 探测 1 次，落在  6
  14 → H= 1 探测 1 次，落在  1
  23 → H=10 探测 1 次，落在 10
   1 → H= 1 探测 2 次，落在  2
  68 → H= 3 探测 1 次，落在  3
  20 → H= 7 探测 1 次，落在  7
  84 → H= 6 探测 3 次，落在  8
  27 → H= 1 探测 4 次，落在  4
  55 → H= 3 探测 3 次，落在  5
  11 → H=11 探测 1 次，落在 11
  10 → H=10 探测 3 次，落在 12
  插入总探测 21 次
```

`27` has the worst time of it: `H = 1`, but slots 1, 2 and 3 are already taken (14 in 1, 1 in 2, 68 in 3), so it walks to slot 4 for 4 probes.

After all insertions the table looks like this:

```
槽:   0   1   2   3   4   5   6   7   8   9  10  11  12
值:  空  14   1  68  27  55  19  20  84  空  23  11  10
```

The seventh key, `84`, wanted slot 6, found `19` there, and landed in 8; the ninth key, `55`, started at 3 and ended in 5. **Linear probing packs synonyms into contiguous runs.** Counting them: slots 1–8 form one run of 8, slots 10–12 form a run of 3 — two clusters, the longest 8 slots. Delete any element in the middle and later lookups break, as we will see.

## Search cost: 1.91 on success, 4.23 on failure

```
线性探测：成功 ASL = 1.91，失败 ASL = 4.23
```

The successful search count is just the total number of probes spent inserting each key: sum 21, average `21 / 11 = 1.91`.

Failure is measured the way the source code does it: **start from each of the 13 slots, probe right until the first empty slot, and count the steps including that empty slot**. Slot by slot:

```
槽号:  0  1  2  3  4  5  6  7  8  9 10 11 12
次数:  1  9  8  7  6  5  4  3  2  1  4  3  2
```

The sum is 55, and `55 / 13 = 4.23`. Starting from slot 1 is the worst: it crosses the whole 8-slot run 1–8 and stops at the empty slot 9, 9 probes. Slot 9 itself is empty, so it stops in 1.

Plugging α = 0.85 into the textbook formulas:

- Success: `½(1 + 1/(1 - 0.85)) = ½ × 7.67 ≈ 3.83`
- Failure: `½(1 + 1/(1 - 0.85)²) = ½ × 45.44 ≈ 22.72`

Both measured values (1.91 and 4.23) are far below the formulas. The formulas assume **uniformly random** keys and a long-run average load, whereas these are 11 hand-picked keys that happen to spread better than random, and the empty slot 9 means no probe wrapped past the end. **An 11-key sample says little about an expectation**; the formulas describe the trend — as α approaches 1, failure cost shoots up — while the measurement describes one concrete table. Failure costs 2.21 times as much as success here, and that direction matches the formulas.

![The source in the terminal: linear probing and separate chaining built side by side](/images/c-ds/hash-table/01-terminal-code.png)

## Separate chaining

```
链地址法结构（同义词用链表挂）：
  [ 1]: 27 1 14
  [ 3]: 55 68
  [ 6]: 84 19
  [ 7]: 20
  [10]: 10 23
  [11]: 11
  冲突的关键字 5 个（11 个关键字落在 13 个槽里）
```

Separate chaining does not probe; synonyms hang on a linked list (the source inserts at the head, so the chain order is the reverse of insertion: 14 → 1 → 27, with 27 at the front). The 11 keys occupy only 6 of the 13 buckets, and the longest chain has 3 nodes (bucket 1: 27 → 1 → 14), leaving 7 buckets empty. The collision count sums "chain length minus one" over non-empty buckets: `(3-1)+(2-1)+(2-1)+(2-1) = 5`.

The measured successful ASL for chaining is 17 / 11 = **1.55**. The chain length distribution is 3, 2, 2, 1, 2, 1 (three chains of length 2, two of length 1); a chain of length m costs `(m+1)/2` on average from the head, so the total is `6 + 3 + 3 + 1 + 3 + 1 = 17`. The theoretical value is `1 + α/2 = 1 + 0.425 = 1.43`. The measured value is 0.12 higher because three of the 11 keys landed in one bucket while the formula assumes uniform hashing. **Changing insertion order changes positions within a chain but not chain lengths**, so the average cost is driven by the lengths, not the order.

Against linear probing's 1.91, chaining is cheaper on this sample, and deletion is just unlinking a node — no tombstone needed.

![Running it: the actual probe counts for both collision strategies](/images/c-ds/hash-table/02-terminal-run.png)

## Deleting 68: tombstone versus clearing

The real hazard of linear probing is not performance, it is deletion. I ran a controlled experiment on a copy: same 13-slot table as above, delete 68 from slot 3.

**Option A: clear slot 3 to empty.** Then search for 55, 27 and 1:

```
清空槽 3 后：
查 55 → 1 次探测，在槽 3 遇空 → 找不到
查 27 → 3 次探测，在槽 3 遇空 → 找不到
查  1 → 2 次探测，在槽 2 找到
```

55 hashes to 3; it used to be found by "slot 3 occupied → move to 4", eventually reaching 5. Once slot 3 is empty, the search stops early, and 55 and 27 are still in the table but cannot be found. **Clearing a slot cuts the probe chain.**

**Option B: leave a tombstone (deleted marker) in slot 3**, and have search step over tombstones:

```
打墓碑后：
查 55 → 3 次探测，找到
查 27 → 4 次探测，找到
查  1 → 2 次探测，找到
```

All three keys are found again. The price is that tombstones do not count as empty: a failed search walks over them until a truly empty slot, so accumulating tombstones effectively raises α until you rehash. The textbook mentions marking deleted entries in 9.3; in real code this is the first trap you step into.

## Load-factor sweep: from 0.35 to 1.00

Keeping the same 11 keys and varying the table size P, linear probing gives:

```
P    α     成功 ASL   失败 ASL   簇数  最长簇
13   0.85   1.91       4.23       2     8
17   0.65   1.18       2.71       4     6
19   0.58   1.27       2.26       5     5
23   0.48   1.00       1.83       5     3
29   0.38   1.36       1.62       6     3
31   0.35   1.00       1.52       7     3
```

Failure ASL decreases monotonically as α falls (4.23 → 2.71 → 2.26 → 1.83 → 1.62 → 1.52), which is solid. Success ASL does not: P = 29 gives 1.36, worse than P = 23's 1.00, because `key % 29` happens to cluster a couple of keys. **With only 11 keys, trust the failure trend, not the individual jumps in success.**

One boundary case: `P = 11` means α = 1.00. The 11 keys fill all 11 slots, leaving **no empty slot at all**. The source's failed-search enumeration ("probe from each slot until an empty slot") would **loop forever** on a full table. That is not a bug; it is a reminder that linear-probing failure analysis assumes at least one empty slot, so α must stay strictly below 1.

Chaining under the same sweep:

```
P    α     实测成功 ASL   公式 1+α/2   最长链
11   1.00   1.18           1.50          2
13   0.85   1.55           1.43          3
17   0.65   1.09           1.32          2
19   0.58   1.27           1.29          2
23   0.48   1.00           1.24          1
```

At α = 1.00, and even above, chaining still inserts and finds keys; chains simply get longer, and the worst case degenerates to sequential search.

## What I took away: choosing a collision strategy

| Method | How it works | Strengths | Weaknesses |
|---|---|---|---|
| Linear probing | On collision, take the next slot | No extra memory, cache-friendly | Clusters form easily; deletion needs tombstones |
| Quadratic probing | Jump by `±1², ±2²…` | Breaks up clusters | Probe sequence has limited coverage; table can never fill |
| Separate chaining | Hang synonyms on a list | Simple deletion; load factor can exceed 1 | Pointer overhead, cache-unfriendly |

I checked the coverage limit of quadratic probing quickly: for a prime table size `p`, `i² mod p` takes only `(p+1)/2` distinct values. Measured: `p = 7` covers `{0,1,2,4}` (4 values), `p = 11` covers 6, `p = 13` covers 7, `p = 17` covers 9. So a quadratic-probing table must be resized once it is about half full — which is why it is pickier about α than linear probing.

**A load factor of 0.75 is a rule of thumb.** Larger α means more collisions and slower lookups; smaller α wastes memory. Java's HashMap resizes at 0.75 by default, and Python's dict at roughly 2/3 — not a coincidence, but the balance point between average probes and space utilization. My table at 0.85 already shows the tension: success needs only 1.91 probes, but failure needs 4.23 and the longest cluster spans 8 slots; and if you delete 68 without a tombstone, two keys vanish on the spot.

## Where this departs from the textbook

- The textbook uses table size 13 (its 9.3.4 example); I also use 13, but with my own 11 keys
- The textbook's `SearchHash` takes `p` as an increment to support quadratic probing; I implemented only linear probing (`p = 1`)
- Failure ASL is measured by enumerating "start at every slot and probe to the first empty one"; the textbook derives it theoretically and gives no such enumeration
- I added three things absent from the textbook: the tombstone-versus-clear deletion experiment, the table-size/load-factor sweep, and a reconciliation of measured chaining ASL against its formula