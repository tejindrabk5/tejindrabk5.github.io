---
title: "1.4 Measuring algorithm efficiency: same problem, four solutions, three orders of magnitude apart"
date: 2026-12-11 06:00:00
tags: [C, data structures, time complexity, max subsequence sum, textbook]
categories: [C Data Structures]
---

Section 1.4 defines `T(n) = O(f(n))` and explains how to count basic operations. I could recite the definition after closing the book, but I could not tell you what "O(n²) is slower than O(n)" feels like. A page gives you an order of growth, not a stopwatch reading.

Maximum subsequence sum is the best exercise in this section: one problem with four solutions, running from n³ down to n. Rather than deriving on paper, I wrote all four and ran them against the same data to see what the table actually looks like.

## Four solutions

- `algo1`: enumerate both endpoints, then sum the slice. Three nested loops, O(n³)
- `algo2`: fix the left endpoint, extend right while accumulating. The innermost repeated sum disappears, O(n²)
- `dc`: divide and conquer; best of left half, right half, and crossing the midpoint, O(n log n)
- `algo4`: one online scan; reset `sum` to zero the moment it goes negative, O(n)

All four share the signature `int f(int a[], int n)` so that `main` can call them in a loop and print one row per size.

```c
int algo4(int a[], int n) {            /* O(n), online */
    int i, sum = 0, best = 0;
    for (i = 0; i < n; i++) { OP(); sum += a[i]; if (sum > best) best = sum; if (sum < 0) sum = 0; }
    return best;
}
```

Timing alone is not enough, because small sizes hide the difference in order: O(n³) at n=500 is only a few tens of milliseconds and O(n²) is under one, which reads like "both are fine". So there is a second column: a global counter `g_ops` that counts basic operations. It has nothing to do with how fast the machine is, only with the algorithm — and it is the column worth reading.

## The first run looked like a bug

The first version seeded `srand` separately for each N, so each size got its own random data:

```
   500     1516
  1000     1899
  2000     1899
```

Same algorithm, larger input, answer stops moving. It looks exactly like a broken function. It is not: the three sizes were answering three different questions.

The fix is to generate 2000 values once and take prefixes, then add a check — all four algorithms must return the same maximum for a given N.

```
     N   best   1:O(n^3)ms   2:O(n^2)ms    3:nlogn      3:ops   4:O(n)ms      4:ops   same
   500     1516        39.41         0.25       0.03       4488       0.00        500   yes
  1000     1899       313.02         0.98       0.06       9976       0.01       1000   yes
  2000     2092         0.00         4.33       0.11      21952       0.01       2000   yes

sizes where the four answers disagreed: 0
```

`2092` being larger than `1899` is expected: the N=2000 prefix contains a thousand more elements, so its best run can naturally be longer. The three sizes disagree with each other, but within each size all four algorithms agree — that is the actual evidence that none of them is wrong.

## The numbers match the formulas

| Change | Measured | Theory |
|---|---|---|
| N doubles, O(n³) | 39.41 → 313.02 ms, about 8× | 2³ = 8 |
| N doubles, O(n²) | 0.25 → 0.98 ms, about 4× | 2² = 4 |
| N doubles, O(n log n) | 0.03 → 0.06 ms | slightly more than 2 |
| N doubles, O(n) | ops 500 → 1000, exactly 2× | 2 |

The two timing rows land on 8× and 4×, which is 2³ and 2² within the jitter of millisecond clocks. The divide-and-conquer row is too fast to time, but it has `3:ops`: 4488, 9976, 21952.

Divide by N: 4488/500 = 8.98, 9976/1000 = 9.98, 21952/2000 = 10.98. And `log2(500) = 8.97`, `log2(1000) = 9.97`, `log2(2000) = 10.97`. Each size is 0.01 above its log — roughly one extra constant operation per element. **That is the log n in n log n made visible**: double N, and the per-element cost grows by one step, so total cost grows a little over 2×, not 4×.

Section 1.4.3 says time complexity drops constants and keeps only the order. This table is what that sentence looks like when it has numbers in it. 40 ms versus 4 ms is a 10× gap and still feels like "wait a moment"; n³ versus n is two orders of magnitude, and one more doubling turns milliseconds into minutes.

The `1:O(n^3)ms` cell for N=2000 reads 0.00 — not because it got faster, but because the code guards with `if (n <= 1000)` and that row never ran. Extrapolating from 313 ms at N=1000, 2000 would take about two and a half seconds. A zero in a results table can mean "not measured" just as easily as "very fast"; the two look identical in the report, so you have to remember which one you wrote.

![Source in the terminal with cat -n: four functions plus a global operation counter](/images/c-ds/measuring-algorithm-efficiency/01-terminal-code.png)

![Running it: three sizes, four algorithms, and a consistency check](/images/c-ds/measuring-algorithm-efficiency/02-terminal-run.png)

## On the precision of `clock()`

The O(n) column reads 0.00 / 0.01 throughout. Two thousand additions take under ten microseconds on a modern CPU, while `clock()` ticks at roughly one microsecond — so what that column measures is mostly noise. One background process, one frequency change, and the number moves.

Which is why the column I actually read is `4:ops`: 500, 1000, 2000, exactly equal to N every time. That number is far more trustworthy than milliseconds. It does not wobble because something else is running, it does not shift when the CPU throttles, and ten runs on the same input produce the same count every time.

Turn it around: any performance number that comes from a single run deserves the question "would this be the same number if I ran it again?" If the answer is no, it is not measuring your algorithm — it is measuring the machine's mood.

Complexity analysis ends up as one line of formula on paper, but a formula only gives you the trend. What tells you how slow it actually is on your own hardware is a table with both a clock and a counter in it.

## What I took away

**1. A counter is far more reliable than `clock()`.** Millisecond timings get disturbed by background processes, frequency scaling, and cache state; operation counts depend only on the algorithm and the data. **Run the same input ten times and the count never changes.** Count operations first, then talk about time.

**2. Before comparing times, make sure it is the same data.** My first version seeded each N separately, so a larger N produced a smaller answer and it looked like an algorithm bug. **Controlling variables is rule one of any experiment, benchmarks included** — same input file, same seed, same machine.

**3. An answer-consistency check beats staring at a column of numbers.** All four algorithms must return the same maximum, so any disagreement surfaces immediately. **The most common failure in performance work is "faster and wrong".** A cross-check catches that before the stopwatch does.

**4. Big-O promises a trend, not a constant.** 40 ms and 4 ms differ by 10× and both can be called acceptable; n³ versus n is two orders of magnitude, and one more doubling splits minutes from milliseconds. **The question is not "how fast is it now" but "what happens at ten times the size".**

**5. Be suspicious of 0.00, do not celebrate it.** The N=2000 cell is 0.00 because `if (n <= 1000)` skipped the row. **Any sudden speed-up should send you into the code looking for "did this even run".**

**6. Compiler optimisation can falsify an operation count.** I increment `g_ops` by hand, and `-O2` cannot delete it because it has side effects. Estimate by counting loop iterations instead, and vectorisation and unrolling will wreck the arithmetic. **If you want to count operations, give the operation a side effect — write a global, write memory — and stop expecting the compiler to cooperate.**

## Where this departs from the textbook

- Section 1.4.2 gives the derivation of `T(n)` but no runnable code; the four maximum-subsequence functions are mine, following the pseudocode
- The `g_ops` counter is not in the textbook; it exists so that "number of basic operations" becomes a printable number
- The `if (n <= 1000)` guard is mine, otherwise the n³ path at N=2000 takes two and a half seconds and the screenshot takes forever
- Timing uses `clock()`; the textbook does not discuss its resolution, so I flagged "anything below a millisecond is not trustworthy"
