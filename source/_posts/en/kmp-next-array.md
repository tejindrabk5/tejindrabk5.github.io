---
title: "KMP: the next array is not something you memorize"
date: 2026-11-11 20:30:00
tags: [C, data structures, strings, KMP]
categories: [C Data Structures]
---

KMP is the section of this course most likely to be memorized. `next[1] = 0`, `while (i < m)`, `j = next[j]` — plenty of people can write it from memory and still cannot explain why `next[2]` is 1.

This time I did not memorize anything. I made the program print the table and worked the rule backwards from the output.

## Start with the table

![Terminal: next / nextval for three patterns, plus BF vs KMP comparison counts on the same inputs](/images/c-ds/kmp-next-array/02-terminal-run.png)

```
  t = abaabcac     j      :  1  2  3  4  5  6  7  8
                      t[j]   :  a  b  a  a  b  c  a  c
                      next   :  0  1  1  2  2  3  1  2
                      nextval:  0  1  0  2  1  3  0  2
```

Look at position 4 of `abaabcac`: `next[4] = 2`. What it means: `t[1..3]` is `aba`, the longest proper prefix that is also a suffix of that prefix is `a` (length 1), so on a mismatch `j` moves to `1 + 1 = 2` and comparison continues.

Position 6, `next[6] = 3`: `t[1..5] = abaab`, and the longest substring that is both prefix and suffix is `ab` (length 2), so `2 + 1 = 3`.

With that conversion the table stops needing memorization — it is "how self-similar the substring before this position is", plus one. The `+1` is purely an artifact of 1-based indexing; go 0-based and it disappears, which is exactly why KMP code online never matches the textbook.

`GetNext` is really **KMP computing its own next array**: `i` walks forward, `j` tracks how long a prefix/suffix match is currently established, and on a mismatch `j = next[j]` steps back. The first time I understood that recursion I sat with it for a moment — computing next is itself using next.

## Put the numbers side by side and you can see what KMP earns

![Xcode: GetNext / GetNextVal / IndexKMP / BF, four functions](/images/c-ds/kmp-next-array/01-xcode-kmp.png)

```
  s                        t       pos   BF          KMP
  ababcabcacbab            abcac   6     16/5        12/2
  aaaaaaaaab               aaab    7     28/6        16/6
  aaaaaaaaaaaaaaaaaaaaab   aaaaab  17    102/16       38/16
```

The format is "character comparisons / backtracks".

The first case saves little (16 to 12) because that string has almost no repetition. The third drops from 102 to 38, close to the order of `n` — that is KMP's selling point: `i` never backs up.

But notice that in the third case **both algorithms backtrack 16 times**. KMP is not "no backtracking"; it is "`i` does not backtrack, only `j` does". After `j` moves to `next[j]` the characters still have to be compared again; what is saved is dragging the pointer into `s` back. Reading "KMP does not backtrack" as "there is no backtracking action" is simply wrong.

## I fell over here, on a counter

My first `IndexKMP` counted like this:

```c
while (i <= ls && j <= lt) {
    ++g_cmp;                                  /* +1 every iteration */
    if (j == 0 || s[i - 1] == t[j - 1]) { ++i; ++j; }
    else { j = next[j]; ++g_back; }
}
```

The `j == 0` branch means "the pattern has walked all the way back, just advance `i`" — and **no character comparison happens there**. But it was counted in `g_cmp`.

The consequence: the next version and the nextval version produced identical numbers, and I briefly concluded the nextval optimization was doing nothing in my implementation. After moving the check so that only real character comparisons count:

```
  aaabaaaab                aaaab   pos 5  next 12/4  nextval 9/1
  aaaaaaaaaaaaaaaaaaaaab   aaaaab  pos 17  next 38/16  nextval 38/16
```

The first row shows the difference: 12 comparisons down to 9, 4 backtracks down to 1. What nextval does is: if `t[j]` and `t[next[j]]` are the same character, stepping there would only compare the same thing again, so step all the way back at once.

The second row is completely unchanged, 38/16 against 38/16. On a pattern as repetitive as `aaaaab`, nextval gains nothing at all.

Thinking about it afterwards: nextval saves the repeated work of "step back, find the same character, step back again". In `aaaaab` the mismatch position in `s` supplies an `a`, and every position `t` could retreat to is also `a`, so it is a comparison that fails either way and cannot be skipped. In `aaabaaaab`, by contrast, the mismatching character from `s` is `b`, and `t[5] = 'b'` would have matched — the plain next array had retreated past a position that could still work.

So "nextval is better than next" is conditional, not a blanket replacement.

## What is actually hard here

Not writing the code. **Accepting that `i` can stay put.**

In BF a mismatch backs up to just past the start, which is intuitive. KMP says "you already compared five characters, and part of those five can be reused, so do not retreat that far" — and that reuse depends on the structure of the pattern, not on the text. Which is why `next` depends only on `t` and can be computed offline.

Once "everything in the table comes from the pattern itself" lands, `next` stops being mystical. It is a lookup table answering "how far back can I afford to go".

## Next

5.2, sparse matrices as triples and their transpose. The `cpot` and `num` arrays confused me on the first read too, but the trick is the standard "count once, then place" pattern — the same family of idea as KMP.

---

**Reproducing it**: [kmp.c](/c-ds/kmp-next-array/kmp.c). Move `++g_cmp` back to the first line of the `while` loop to reproduce the illusion that nextval does nothing.
