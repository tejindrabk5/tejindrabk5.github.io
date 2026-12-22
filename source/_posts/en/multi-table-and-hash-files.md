---
title: "12.5 Multi-list and hash files: 4 head pointers chain 9 records, a 12-key 10-slot hash spills 2 keys; load 1.0 averages 1.7 comparisons and load 4.0 averages 4.9 — and the note's “global overflow chain” isn't what the code does"
date: 2026-12-23 06:40:00
tags: [C, data structures, files, multi-list, hashing, textbook]
categories: [C Data Structures]
---

Section 12.5 covers two file organizations that find records without sorting: **multi-list files use chains, hash files use modulo.** They serve opposite purposes — one looks up by attribute, the other by primary key. The program runs both:

```
多重表：9 条记录，4 个系，每个记录多一个 next 指向同系的下一条
  101 sale  next=-1 
  102 tech  next=-1 
  103 sale  next=0  
  104 hr    next=-1 
  105 tech  next=1  
  106 sale  next=2  
  107 fin   next=-1 
  108 tech  next=4  
  109 hr    next=3  

按系别查（顺链走）：
  tech ：3 条，走 3 步 —— 108 105 102
  sale ：3 条，走 3 步 —— 106 103 101
  hr   ：2 条，走 2 步 —— 109 104
  fin  ：1 条，走 1 步 —— 107

杂凑文件：12 个关键字，5 个桶、每桶 2 槽，h(k)=k%5
  桶0: [25] [85]
  桶1: [41] [96]
  桶2: [12] [37] → 溢出: 52 107
  桶3: [63] [118]
  桶4: [74] [129]
  溢出区共 2 条

杂凑查找（比较次数）：
   12：找到，比较 1 次
   63：找到，比较 1 次
  129：找到，比较 2 次
    7：没找到，比较 4 次
   41：找到，比较 1 次
   96：找到，比较 2 次
```

![Source in the terminal: the multi-list next chain and the hash buckets with their overflow chains](/images/c-ds/multi-table-and-hash-files/01-terminal-code.png)

## Multi-list: 4 head pointers chain 9 records, and head insertion reverses them

`next` holds an **array index** (0..8 for records 101..109), and `-1` marks the end. Chains are built by head insertion:

```c
r[i].next = head[ds[i]];      /* new record points at the old chain head */
head[ds[i]] = i;              /* it becomes the new head */
```

So every chain is in reverse order: sale is 106 → 103 → 101, tech is 108 → 105 → 102, hr is 109 → 104, fin is just 107. Four head entries string 9 records into 4 chains; the price is one extra `next` field per record.

The printed “走 3 步” counts records on the chain and **ignores the head lookup**: `query_multi` first runs `for (i = 0; i < 4; i++) if (!strcmp(depts[i], d)) p = i;` linearly over department names — sale costs 1 string compare, tech 2, hr 3, fin 4. Including the header, the four queries cost 4, 5, 5 and 5 comparisons. With four departments that is noise; with many departments the header needs hashing or sorting too.

If every record is equally likely to be queried, the average position on a chain is `(3×3 + 3×3 + 2×2 + 1×1) / 9 = 16/9 ≈ 1.78` record visits, against 5 comparisons for a sequential scan over the same 9 records. **“A department lookup is O(department size), not O(school size)” is 1.78 against 5 in this example.**

## Hash file: h(k)=k%5, and 4 of the 12 keys collide in bucket 2

Twelve keys against 5 buckets × 2 slots = 10 primary slots cannot fit, so 2 records spill. But the reason is not total capacity — **bucket 2 alone gets 4 keys**: 12, 37, 52 and 107 are all 2 mod 5; the first two take the primary slots and the last two go to the overflow chain. The other four buckets get exactly two keys each.

Comparison counts from the program: 12 takes 1, 63 takes 1, 129 takes 2 (bucket 4 checks 74, then 129), 41 takes 1, 96 takes 2, and **7 takes 4** (bucket 2's slots 12 and 37 are both wrong, then the overflow chain 52 and 107, all four visited before giving up). **A miss costs more than a hit, and that is inherent to hashing**: a hit returns early, a miss must walk the whole chain.

**One sentence in the original note needs correcting.** Takeaway #6 says “here I use one global overflow chain scanned sequentially; a better design hangs an overflow chain off each bucket” — but the code already does the per-bucket version:

```c
if (b[bk][BUCKETSZ - 1].next < 0) b[bk][BUCKETSZ - 1].next = t;
else { int p = b[bk][BUCKETSZ - 1].next; while (ovf[p].next >= 0) p = ovf[p].next; ovf[p].next = t; }
```

The overflow chain hangs off the **last slot of the bucket**, and `hash_search` walks only `b[bk][BUCKETSZ - 1].next` — bucket 0's 25 takes 1 comparison and never touches bucket 2's 52 or 107. `ovf[]` is merely shared storage for all buckets; the chains are per bucket. The note's “improvement” is already implemented, so the criticism does not apply.

There is a real hidden bound instead: `ovf[NR]` has 9 slots (`NR = 9`), while the worst case — all 12 keys landing in one bucket — needs 10 overflow entries. I tested that with ASan using twelve keys all ≡ 2 (mod 5) (2, 7, 12, …, 57): writing the tenth overflow entry to `ovf[9]` reports `global-buffer-overflow`. The demo only spills 2 records, so it never hits the limit.

## Load factor: sweeping 0.4 to 4.0 moves the hit average from 1.0 to 4.9

The note says “keep the load factor below 0.7 and average search stays near 1; past 1 it degenerates into an `O(n)` linked list”. I took the same 5 buckets × 2 slots and inserted random unique keys from 4 to 40 (load 0.4 → 4.0), measuring the hit average over every inserted key and the miss average over 200 absent keys:

| keys n | load factor | overflow entries | hit mean | miss mean |
|---|---|---|---|---|
| 4 | 0.4 | 0 | 1.00 | 2.00 |
| 6 | 0.6 | 0 | 1.17 | 2.00 |
| 8 | 0.8 | 0 | 1.38 | 2.00 |
| 10 | 1.0 | 2 | 1.70 | 2.43 |
| 12 | 1.2 | 4 | 2.08 | 2.85 |
| 14 | 1.4 | 5 | 2.29 | 3.06 |
| 16 | 1.6 | 7 | 2.44 | 3.41 |
| 20 | 2.0 | 10 | 2.75 | 3.96 |
| 24 | 2.4 | 14 | 3.29 | 4.70 |
| 30 | 3.0 | 20 | 4.07 | 5.80 |
| 40 | 4.0 | 30 | 4.92 | 7.84 |

- **“Below 0.7 stays near 1” is basically right**: n=4/6/8 average 1.00 / 1.17 / 1.38 for hits, 2.00 for misses (both slots of the bucket get checked).
- **“Past 1 it degenerates to O(n)” is too dramatic**: load 1.0 averages 1.70 comparisons on a hit, 2.0 averages 2.75, 4.0 averages 4.92 — a gentle straight rise (the average chain grows linearly with `n/5`), with no cliff at 1.0. What climbs steeply is the miss average: 2.43 → 3.96 → 7.84.
- **You can spill below a load factor of 1**: at n=10 there are exactly 10 slots and random keys still push 2 records into overflow. Overflow depends on collision distribution, not total capacity.
- The original example's load factor 12/10 = 1.2 sits at the “n=12, 4 overflow” row (it only spills 2 because its key distribution is friendlier than random). Those 12 keys mod 5 distribute 2/2/4/2/2 — very even except bucket 2.

## Choosing a modulus: “pick a prime” is not enough

The note says the divisor method should pick a prime. Running the example's 12 keys against different moduli:

| modulus m | largest bucket | empty buckets |
|---|---|---|
| 5 | 4 | 0 |
| 7 | 2 | 0 |
| 8 | 3 | 0 |
| 10 | 2 | 1 |
| 11 | **9** | 7 |
| 13 | 3 | 4 |

**11 is prime, yet it shoves 9 of the 12 keys into one bucket.** The reason is in the keys: 52, 63, 74, 85, 96, 107, 118, 129 form an arithmetic progression with step 11, so mod 11 they all land in bucket 8. Picking a prime only guards against keys that are an arithmetic progression in the modulus itself; it does nothing when the key differences happen to be another number. The usual fix is to mix the key first (multiplicative hashing, a mixing function), or follow Java `HashMap`: bucket count a power of two, then XOR the high bits into the low bits.

The note's claim that `k % 8` pushes all even keys into even buckets is correct: twelve consecutive even keys mod 8 land in buckets 0/2/4/6 three each, while 1/3/5/7 stay empty — 8 is a power of two, so the low bits of the key become the low bits of the bucket unchanged.

![Running it: a department chain finishes in 3 steps, looking up 7 takes 4 comparisons](/images/c-ds/multi-table-and-hash-files/02-terminal-run.png)

## What I took away

**1. A multi-list file is a database's secondary index.** Primary-key lookups use a hash or a B+ tree; non-key attributes like department use a multi-list file. Each chain's length equals that attribute value's record count, so a department lookup is O(department size): 4 chains over 9 records average 1.78 visits, against 5 for a sequential scan.

**2. Head insertion reverses the chain — an implementation detail, not a bug.** If the business rules require insertion order, append at the tail or sort afterwards. Tutorial diagrams usually show ascending order, which makes people assume chain order equals record order; the actual output here is 106 103 101.

**3. Storing an index in `next` beats storing a pointer: it can be dumped and serialized.** A file of raw pointers is worthless on another machine where addresses change. A “pointer” on disk has to be an offset or index to mean anything.

**4. The measured load-factor curve is a slope, not a cliff.** From 0.4 to 0.8 hits average 1.00–1.38 comparisons; 1.0 averages 1.70; 4.0 averages 4.92. Misses cost more than hits (2.00 → 7.84) because a miss checks both bucket slots and the whole overflow chain. Real hash tables resize around 0.75 to cut the miss tail.

**5. Choosing a modulus is about key distribution, not just primality.** The example's keys contain an arithmetic run with step 11, so the prime 11 puts 9 keys in one bucket while 5 peaks at 4. Check for arithmetic structure first, or use a mixing function directly.

**6. The overflow chain in this code is already per-bucket; the note's criticism is wrong.** The chain hangs off `b[bk][BUCKETSZ-1].next` and lookups walk only their own bucket's chain; `ovf[]` is merely shared storage. What actually needs fixing is capacity: `ovf[NR]` has 9 slots, and 12 keys in one bucket overflow it on the 10th entry (reproduced with ASan).

**7. Together, these two structures are today's database.** B+ tree for primary indexes, inverted files for full-text search, hash indexes for equality lookups (MySQL's MEMORY engine, PostgreSQL's hash index). This section looks old, but it is the ancestor of every index.

## Where this departs from the textbook

- The textbook teaches multi-list files with “student record + department pointer”; I use 9 records with head-inserted chains, print the `next` values, and add the header lookup cost (1–4 `strcmp` across 4 departments) plus the average chain position of 1.78 under a uniform query distribution.
- The textbook's hash example gives no overflow area and no miss case; I added both and point out that the 2 overflow records both come from bucket 2 alone.
- The textbook covers “chaining” and “open addressing”; I use “buckets + per-bucket overflow chain” (a chaining variant). The note called it a global overflow chain, which contradicts the code; corrected here.
- The textbook does not discuss load factor or modulus choice; I added measured tables: hit/miss averages for load 0.4–4.0 and the largest bucket for the 12 sample keys under moduli 5/7/8/10/11/13 (prime 11 is the worst, 9 keys in one bucket).
- Verified with ASan that `ovf[NR]` (9 slots) overflows when 12 keys all hash to one bucket.