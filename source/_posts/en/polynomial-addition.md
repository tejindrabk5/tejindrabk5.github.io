---
title: "Adding two polynomials: B is gone when it returns, and one term never cancels"
date: 2026-10-27 22:05:00
tags: [C, data structures, polynomials, linked list]
categories: [C Data Structures]
---

The code in this section is longer than anything before it, but the idea is one sentence: two lists sorted by ascending exponent walk forward like a merge sort, the smaller exponent stays, an equal exponent adds its coefficients together.

Running it, the first things I hit were two facts the textbook does mention, both in passing.

## B does not survive the call

The signature is `void AddPolyn(LinkList *Pa, LinkList *Pb)`, and the comment says "destroys polynomial B". I read that as "move B's nodes into A", so after the call I printed B to check it had become empty.

NULL.

Not "empty list" — the pointer no longer refers to valid memory. The function ends with two lines:

```c
if (qb) pre->next = qb;      /* B has leftovers, hang the rest on */
free(hb);
*Pb = NULL;
```

So the caller's `Pb` variable is dead the moment the function returns. The design felt odd at first, but it makes sense: the nodes moved into A, B's head node has no further use, and not freeing it would be a leak.

The dangerous part is a caller who does not know this. Any later use of `Pb` — printing, inserting, freeing — is now operating on freed memory. That is the same pit as the `heap-use-after-free` from the previous post, except this time it is by design rather than a mistake.

## Three branches, one easy to miss

![AddPolyn in Xcode: all three cases live inside the while loop](/images/c-ds/polynomial-addition/01-xcode-addpolyn.png)

The merge is a single while with three branches:

the smaller exponent stays where it is (`pre = qa; qa = qa->next;`), the larger one is unlinked from B and inserted before A's current node, and equal exponents add their coefficients.

In the first two branches `pre` has to move along, otherwise the next insertion lands in the wrong place. My first version forgot `pre = qa` in the "equal exponent, non-zero coefficient" branch, and everything after the first matching exponent came out scrambled — `pre` was still pointing at the previous node, so the new node got inserted back on top of it.

This kind of bug does not crash. It just makes the result shorter, and the missing terms are missing in a very regular pattern, which looks almost intentional.

## Zero coefficients must be deleted, but floats do not cooperate

The textbook uses `float coef` and tests the coefficient with `qa->data.coef == 0`. With integer coefficients that is fine; the textbook example (`9x^8` against `-9x^8`) cancels exactly, and the delete branch is exercised once.

Switch to decimals and it breaks. I added `0.3x^2` to `0.6x^2`, then added `-0.9x^2`:

![Terminal: the textbook example passes, the second case does not cancel cleanly](/images/c-ds/polynomial-addition/02-terminal-run.png)

The answer should be zero. The program says:

```
途中  0.9x^2
结果  5.96046e-08x^2
最后一项的 coef = 5.96046448e-08
它 == 0.0f 吗: 不是
```

`0.3 + 0.6` is not exactly 0.9 in float, and subtracting 0.9 leaves `5.96e-08`. That is not equal to zero, `== 0` cannot see it, and the polynomial keeps a term that is invisible but real.

The textbook never discusses this because it treats `coef` as a mathematical real. The engineering fix is to test the magnitude:

```c
if (fabs(qa->data.coef) < 1e-6) { ... }
```

One extra `#include <math.h>` and one convention for "how small counts as zero". The convention has no universal answer — 1e-6 or 1e-9 depends on the scale of your coefficients — but `== 0` cannot be it.

## Is the first case actually right

Textbook example: `A = 7 + 3x + 9x^8 + 5x^17`, `B = 8x + 22x^7 - 9x^8`, and the sum should be `7 + 11x + 22x^7 + 5x^17`, with `x^8` cancelling.

The run prints:

```
A   = 7 + 3x + 9x^8 + 5x^17
B   = 8x + 22x^7 - 9x^8
A+B = 7 + 11x + 22x^7 + 5x^17
抵消掉的结点: 1
```

That matches the hand calculation. The "nodes cancelled: 1" line is a counter I added, `g_del`; the textbook has no such thing. It exists purely to confirm the delete branch actually ran instead of being skipped.

Without it, comparing only the final result tells you nothing — the `x^8` term is not supposed to be in the output either way.

## One precondition

The whole algorithm depends on the lists being sorted by ascending exponent. The textbook says so once, in the type definition, where it is easy to skim past.

I tried writing `A` as `5x^17 + 7` (descending), and the output became `8x + 22x^7 - 9x^8 + 5x^17 + 7` — numerically it happens to still add up, but the terms are in the wrong order. If the two polynomials share an exponent in that situation, they are not combined; each keeps its own term.

So the input either has to be built in order, or sorted first. The textbook's `CreatePolyn` reads from the keyboard and inserts each term in place, so it is ordered by construction. I rewrote it to append from an array for reproducibility, which means the precondition is now mine to guarantee.

## Next

Chapter 3, stacks and queues. 3.1 is type definitions with nothing to run, so we go straight to 3.2, stack applications: bracket matching and expression evaluation. The second is the part of this chapter most worth running for real: the operator precedence table looks simple, but with two stacks (operands, operators) working together, one missed pop gives you a wrong answer.

---

**Reproducing it**: [polyn.c](/c-ds/polynomial-addition/polyn.c), `clang -std=c99 -Wall -Wextra`, zero warnings. To see the float case yourself, change `== 0` to `fabs(...) < 1e-6` and run again — the second case comes out as an empty list.
