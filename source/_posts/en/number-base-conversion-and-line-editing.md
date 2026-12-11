---
title: "3.2.1 and 3.2.3 Base conversion and line editing: one stack reverses order, the other undoes edits"
date: 2026-12-12 06:40:00
tags: [C, data structures, stack, base conversion, line editing, textbook]
categories: [C Data Structures]
---

Section 3.2 crowds five examples into one section: base conversion, bracket matching, line editing, mazes, and expression evaluation. Bracket matching and mazes got their own posts, so this one takes the two smallest — **small enough to skip, and yet the two purest answers to "why does a stack exist at all".**

```
== 3.2.1 Base conversion (the stack: remainders come out backwards, hence a stack) ==
  1348 -> octal:     2504
  1348 -> binary:    10101000100 (11 digits)
  1348 -> hex:       544
  255  -> base 36:   73
  -97  -> base 4:    -1201

== 3.2.3 Line editing (# backspace, @ kill line, both are stack "undo") ==
  input whli##ilr#e(s#*s)        -> while(*s)     (# 4 times, @ 0, 9 effective chars)
  input outcha@putchar(*s=#++)   -> putchar(*s++) (# 1 time,  @ 1, 13 effective chars)
  input abc##de#f#g              -> adg           (# 4 times, @ 0, 3 effective chars)
```

![Source in the terminal: modulo-push conversion plus the backspace stack](/images/c-ds/number-base-conversion-and-line-editing/01-terminal-code.png)

## Base conversion: why a stack is unavoidable

Everyone can write decimal to octal by hand: `1348 % 8 = 4`, `168 % 8 = 0`, `21 % 8 = 5`, `2 % 8 = 2`, `0`. **The remainders come out as 4, 0, 5, 2, but the answer reads 2504 — the order is reversed.**

That is the stack's only job here: **flip the order of production.** No searching, no matching, just a pure reversal buffer. The simplest possible form of a stack.

```c
static void convert(long n, int base, char *out) {
    SqStack s; int neg = 0, i = 0; long m = n;
    init(&s);
    if (n < 0) { neg = 1; m = -n; }
    if (m == 0) push(&s, 0);                 /* 0 must push one zero, or the output is empty */
    while (m > 0) { push(&s, (int)(m % base)); m /= base; }
    if (neg) out[i++] = '-';
    while (s.top > 0) out[i++] = DIGITS[pop(&s)];
    out[i] = '\0';
}
```

Three details worth remembering:

1. **`m == 0` needs its own branch.** Without it, `while (m > 0)` never executes and the output is an empty string. Input 0, output "". It is the archetypal boundary bug, and it survives testing because nobody thinks to test zero.
2. **Write the sign first, then drain the stack.** `-97` in base 4 is `-1201` with the minus on the far left, so it cannot be appended inside the loop. This is also why the fixed pattern is "take the absolute value, remember the sign": C's `%` returns a negative remainder for negative operands (`-97 % 4 = -1`), so pushing directly yields a negative "digit" and `DIGITS[-1]` is an out-of-bounds read.
3. **`DIGITS` covers bases 2 through 36.** The textbook stops at octal; I generalised to base 36, verified by `255 -> 73` since 7×36 + 3 = 255.

`1348` in binary is 11 digits, so a 64-slot `int` stack covers anything up to 2^64 — **the depth is the digit count, it cannot overflow.** That is safer than the recursive form: `conversion(n/8)` burns one call frame per digit, eleven frames for a 32-bit value, and with 64-bit values plus a few layers of business logic the call stack gets tight. **When a recursion can become a loop, make it a loop — not for style, but to avoid stacking ten frames on top of someone else's stack.**

## Line editing: `#` is pop, `@` is clear

```c
for (i = 0; src[i]; i++) {
    if (src[i] == '#') { (*bs)++; if (n > 0) n--; }      /* backspace: drop the previous character */
    else if (src[i] == '@') { (*at)++; n = 0; }          /* kill line: empty the buffer */
    else dst[n++] = src[i];
}
```

A character array plus a top index `n` does the job, and **nothing is actually popped — `n` just decrements**, because the discarded character is never read back and will be overwritten anyway. Small trick, worth knowing: **if the popped value is unused, do not pop it, move the index.**

Checking the three cases:

- `whli##ilr#e(s#*s)`: `whli` loses two characters to the `#`s, giving `wh`; then `ilr` minus one gives `whil`; `e` makes `while`; `(s` loses `s` to another `#`; `*s)` completes it → `while(*s)`. **The most ordinary line in all of C.**
- `outcha@putchar(*s=#++)`: `outcha` is wiped by `@`, then `putchar(*s=`, then `#` deletes the `=`, then `++)` → `putchar(*s++)`. **The textbook picks these because they look like someone actually typing code**, which makes the effect obvious at a glance.
- `abc##de#f#g`: `abc` loses two, leaving `a`; `de` gives `ade`; `#` gives `ad`; `f` gives `adf`; `#` gives `ad`; `g` gives `adg`.

**The easiest thing to break is backspace on an empty line.** Write `n--` without the `n > 0` guard and a leading `#` drives `n` to -1, after which `dst[n++]` writes to `dst[-1]` and tramples the stack. **With the guard, backspace on an empty line is harmless — which is exactly why every editor refuses to delete past the start of the line.**

Taken together, the three cases are a complete model of "describe editing as a stream of characters": `#` and `@` are instructions, `dst` is the document state, and the loop is a tiny interpreter.

![Running it: 1348 to 2504, whli##ilr#e(s#*s) to while(*s)](/images/c-ds/number-base-conversion-and-line-editing/02-terminal-run.png)

## One at the bottom, one at the top

Put the two examples side by side and you get two directions of stack use:

| | Base conversion | Line editing |
|---|---|---|
| Where the top is | least significant digit (computed last) | most recently typed character |
| When popping | once, after all computation | continuously, while typing |
| What the popped value is for | output (the value is wanted) | discard (the value is not) |
| Depth | digit count, predictable | line length, bounded |

**The first is deferred output; the second is in-place undo.** One must genuinely pop because the value gets printed; the other can just move a pointer because the value is thrown away. That single difference decides whether you need a real stack or an array and an index.

## What I took away

**1. A stack's value is not storage, it is reversal.** Base conversion, postfix expressions, function return addresses, browser back — all are cases where production order and consumption order are opposite. **To decide whether you need a stack, ask whether later results must be handled first.**

**2. Line editing is the canonical "stack without pushes".** No explicit push or pop, just an index moving. **This implicit stack is faster than calling push/pop but much harder to read** — in team code, wrap it in a `Stack` anyway, because in six months nobody remembers whether `n` is a length or a top.

**3. `#` and `@` are the line-editing language of ed and sed.** After this section you can see why `sed`'s `d` (delete line) and `s/x/y/` (substitute) are shaped the way they are — **they describe edits as a character stream rather than modifying a file directly.**

**4. Base conversion's depth equals the digit count, so it is bounded.** Use an array stack, not a linked one; `MAXS = 64` covers a 64-bit integer. **Any recursion or stack with a predictable depth gets an array.** A `malloc` per operation is pure waste in a hot loop this small.

**5. Handle the sign separately; never trust the sign of `%`.** C's `%` returns a negative remainder for negative operands (`-97 % 4 = -1`), so pushing directly produces a negative "digit" and `DIGITS[-1]` reads out of bounds. **Absolute value first, remember the sign — that is the fixed pattern.**

**6. Zero is the input everyone forgets.** `while (m > 0)` never runs at `m = 0` and the output is empty. **Test zero, the empty string, and the single element separately.** None of them occur in "normal use", which is why they are always found in production.

## Where this departs from the textbook

- Section 3.2.1 stops at decimal to octal; I extended it to bases 2 through 36 and added negative numbers
- The textbook's `conversion` uses `InitStack`/`Push`/`Pop`; I folded them into one struct to keep the listing short
- Section 3.2.3's `LineEdit` processes one character at a time; mine processes a whole line and counts `#` and `@`
- The third example, `abc##de#f#g`, is mine, added specifically to show consecutive backspaces
