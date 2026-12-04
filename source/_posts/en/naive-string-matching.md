---
title: "Brute-force matching: where that i = i - j + 2 line comes from"
date: 2026-11-08 22:00:00
tags: [C, data structures, strings, brute force]
categories: [C Data Structures]
---

Strictly speaking there is no technique in this algorithm. Two pointers walk from the start to the end; when they disagree, shift the pattern one slot and start over.

What stopped me on the first read was one line:

```c
else { i = i - j + 2; j = 1; }
```

`j = 1` is easy: on a mismatch the pattern starts over. But `i - j + 2`? Where does the 2 come from?

## That line exists to cover for 1-based indices

The textbook's strings are 1-based: `s[1..n]`, `t[1..m]`. Suppose this attempt started at the k-th character of `s`, and we are now comparing `s[i]` against `t[j]`. Because both advance in step, `i - j` is exactly `k - 1`.

The next candidate start is `k + 1`, which is `i - j + 2`.

With 0-based indices the same thing is `i = i - j + 1`. One character of difference, and the line looks like black magic. I wrote both and ran them; identical results, different index base.

## Turning it into something countable

The textbook only says "worst case O(n*m)" and gives no numbers. So I added `g_cmp`, incremented on every character comparison:

![Xcode: the BF main function and the g_cmp counter](/images/c-ds/naive-string-matching/01-xcode-bf.png)

![Terminal: five cases, worst-case growth, and a 4000-character comparison](/images/c-ds/naive-string-matching/02-terminal-run.png)

```
text s                         pattern  pos  cmp    note
ababcabcacbab                  abcac    6    16     textbook example
aaaaaaaaab                     aaab     7    28     long run of a's, fails at the last char
aaaaaaaaaaaaaaaaaaaaab         aaaaab   17   102    same shape, longer
hello world                    world    7    11     ordinary hit
hello world                    wor1d    0    14     one char off
```

The textbook's classic case takes 16 comparisons and finds `abcac` at position 6. I checked that number by hand and it holds: of the first five candidate starts, three fail on the first character, one compares two characters, one compares five, and the last start gets through all five.

## Strings made entirely of a's are its hell

`s = a^(n-1) b` and `t = a^(m-1) b` (say `aaaaaaaab` looking for `aaab`) is BF's classic worst case: every start has to compare all the way to the pattern's last character before noticing the mismatch, then retreat to the slot next to the start.

```
  n    m    n*m    cmp    cmp/(n*m)
  8    2    16     14     0.88
  16   4    64     52     0.81
  32   8    256    200    0.78
  56   14   784    602    0.77
```

The measurements stay within 25% of `n*m`, which says the constant is small and the growth is the product. **A product means doubling the length quadruples the cost.** At tens of thousands of characters this stops being "a bit slow".

While I was there, a 4000-character case:

```
4000 a's + b, pattern aaaaab:
  BF     pos 3996   23976 comparisons   0.046 ms
  strstr pos 3996   (counter is inside libc) 0.016 ms
```

`23976` is 3996 candidate starts times 6 comparisons, almost exactly.

One clarification: `strstr` being three times faster is **not** because it is an "optimized BF". macOS libc runs something in the two-character-skip family (a Boyer-Moore-Horspool variant). It works as a control group, but calling it "an improved BF" would be wrong.

## I fell over while writing the test

My first attempt at that comparison looked like this:

```c
g_cmp = 0;
const char *hit = strstr(big, "aaaaab");
printf("BF on 4000 a's + b : %ld comparisons\n", g_cmp);
```

The output was `0 comparisons`.

I stared at it for thirty seconds assuming the counter had not been initialized, then realized: `g_cmp` belongs to my own `BF()`. `strstr` has never heard of it. That line printed "I called a function that never touches my counter, then asked it how many comparisons it made".

The two lines above exist because I split it: call `BF()` and take its number, then time `strstr` separately.

## This section is really setting up 4.3

BF's problem is not in the implementation details, it is the strategy: **on every mismatch it throws away everything that already matched**.

Searching `aaab` in `aaaaaaaab`, the first three comparisons already established "there are three a's in a row here". After the mismatch it backs up and re-establishes that from the next `a`. No human does this; you would remember "three a's are already confirmed, start from the fourth".

KMP is exactly that: record "how much has already matched" in a table, and on a mismatch leave `i` alone and move `j` to the position the table names.

Next post computes the next array step by step, deliberately using the textbook's `next[1] = 0` convention, to see how well it survives contact with C.

---

**Reproducing it**: [bf.c](/c-ds/naive-string-matching/bf.c). Moving where `g_cmp` is zeroed gives you different counts — do not ask me how I know.
