---
title: "4.1 / 4.2 String representation: the length byte says 14, strlen says 15"
date: 2026-12-13 06:40:00
tags: [C, data structures, strings, storage representation, textbook]
categories: [C Data Structures]
---

Section 4.1 defines the string ADT; 4.2 gives three storage schemes: fixed-length sequential, heap-allocated, and chunked linked. Of the three, only the fixed-length scheme is used throughout the rest of the book — `Index` and `SubString` in 4.3 are all written against `SString`.

That definition is `typedef unsigned char SString[MAXSTRLEN + 1]`, **with the length in `ch[0]` and characters starting at `ch[1]`.** Which puts it exactly one slot out of phase with the C strings I write every day, and that one slot is where every surprise lives.

## Fixed-length strings: the length hides in byte zero

```c
#define MAXSTRLEN 16
typedef unsigned char SString[MAXSTRLEN + 1];
```

Why `MAXSTRLEN + 1` and not `MAXSTRLEN`? Because one slot has to hold the length. **Sixteen character slots, fifteen usable characters.**

The textbook's `Concat` is straightforward: if the two pieces fit, join them whole; if not, take the first piece plus as much of the second as fits, and return 0 to signal truncation.

```c
int Concat(SString T, SString S1, SString S2) {
    int i, uncut = 1;
    if (S1[0] + S2[0] <= MAXSTRLEN) {
        for (i = 1; i <= S1[0]; i++) T[i] = S1[i];
        for (i = 1; i <= S2[0]; i++) T[S1[0] + i] = S2[i];
        T[0] = (unsigned char)(S1[0] + S2[0]);
    } else {
        for (i = 1; i <= S1[0]; i++) T[i] = S1[i];
        for (i = 1; i <= MAXSTRLEN - S1[0]; i++) T[S1[0] + i] = S2[i];
        T[0] = MAXSTRLEN; uncut = 0;
    }
    return uncut;
}
```

With `MAXSTRLEN = 16`, `"data"` (4) plus `"_structure"` (10) makes 14 — comfortably inside:

```
MAXSTRLEN=16, S1="data"(4), S2="_structure"(10)
Concat 返回 1（0 = 被截断），T[0]=14
按 ch[0] 长度打印：data_structure
```

Note the truncated branch sets `T[0] = MAXSTRLEN`, not `S1[0] + S2[0]`. **The length field has to equal what was actually written, or every later loop bounded by `ch[0]` reads past the data.** If `S2` were 15 characters, `4 + 15 = 19 > 16`, and `T` would hold `"data"` plus the first twelve characters of `S2`, with `T[0] = 16` and a return value of 0 — **that return value is the only warning that you are holding a fragment, and it is remarkably easy to ignore.**

![Source in the terminal: Concat for fixed-length strings, Assign for heap strings](/images/c-ds/string-representation/01-terminal-code.png)

## The 15

To find out whether the thing could be handed straight to `printf("%s")`, I added one line: `strlen((char *)c + 1)`.

```
从 ch+1 当成 C 字符串打印：data_structure
用 strlen 量 SString：15（长度字节被当成了串的一部分）
```

`T[0] = 14`, `strlen` says 15. Off by one. Why?

**`SString` guarantees content in `ch[1]..ch[14]`; it never writes a `'\0'`.** So `strlen` counts fourteen characters and then **does not stop** — it keeps going into `ch[15]`. This run, the leftover byte there happened to be `0x01` (SOH, a control character), which is not zero, so it counted as the fifteenth character; `ch[16]` happened to be 0, so it stopped there.

Which means 15 is **pure luck**. `ch[15]` and `ch[16]` are residual stack bytes: a different compiler flag, a different call stack, one extra function called beforehand, and they hold anything at all. Best case `ch[15]` is 0 and `strlen` reports 14, which "looks right". Worst case none of the 17 bytes is zero and `strlen` walks off the array into neighbouring stack variables — **that is genuine undefined behaviour, and `-fsanitize=address` reports it as a stack-buffer-overflow.**

Worth being precise: this particular run did not go out of bounds. `SString` is 17 bytes (indices 0 through 16), and `ch[15] = 0x01`, `ch[16] = 0` are both inside it. So strictly speaking this was reading uninitialised bytes, not trampling someone else's memory. **But "it did not crash this time" and "the code is correct" are two entirely different claims.** Code that only works because a leftover byte happens to be zero is green in every test environment and breaks the day the compiler version changes.

## Printing straight from ch looks perfectly fine

```
从 ch 直接打印（第一个字节是长度 14）：
```

The output is `data_structure`, which looks exactly right. What actually happened: `printf("%s")` starts at `ch[0]`, reads `0x0E` (decimal 14, the SO control character), **the terminal renders control characters as nothing, so it passes like air**, and only then prints `data_structure`.

The byte is really there. **This kind of "looks correct" output costs the most time to debug**: it gets written to a file, read by another program, uploaded somewhere, and turns into "why is there a stray character at the start" or "why do these two strings never compare equal" — and whoever investigates will never suspect that the length field is being treated as content.

The only safe way to mix with C string functions is: **maintain the length yourself and never touch `strlen`.** Every traversal becomes `for (i = 1; i <= S[0]; i++)`. That is the only form the textbook ever uses on `SString` — **not laziness, but the only correct usage under this representation.**

## Heap strings: one extra int buys interoperability

```c
typedef struct { char *ch; int length; } HString;
```

The length becomes its own `int`, `ch` is `malloc`'d to the exact size, and a `'\0'` is appended:

```
堆串：length=14, ch=data_structure, strlen=14
```

Now `length` and `strlen` finally agree — because `HStrAssign` contains the line `T->ch[len] = '\0'`.

**What do those four bytes buy?** The right to hand this string to any standard library function. `printf`, `strcmp`, `strcpy`, a regex engine, a JSON parser — all require a terminator. **The price is one `malloc`, one `free`, and a field that must be kept in sync with `ch`.** Forgetting to update `length` is the classic heap-string bug. A fixed-length string cannot even have that bug, because the length sits in `ch[0]` and writing characters necessarily updates it.

![Running it: fixed-length versus heap string, and the one character that will not line up](/images/c-ds/string-representation/02-terminal-run.png)

## The three schemes side by side

| | Fixed-length | Heap | Chunked linked |
|---|---|---|---|
| Where the length lives | `ch[0]` (one byte, max 255) | separate `int` | separate `int` |
| Capacity ceiling | `MAXSTRLEN` | available memory | available memory |
| Works with `strlen`/`printf` | **no** | yes | no |
| Storage density | ≈ 1.0 | ≈ 1.0 | 0.3–0.9, depending on chunk size |
| Insert in the middle | O(n) shift | O(n) shift | pointer surgery |
| Memory management | none | `malloc`/`free` | one per chunk |

Only the chunked scheme exists for insertion and deletion, and only it wastes space conspicuously. At `CHUNKSIZE = 4`, **every four characters drag along an eight-byte pointer, so density is `4/12 ≈ 0.33`**; larger chunks help a lot, reaching `80/88 ≈ 0.91` at `CHUNKSIZE = 80`.

**Which is why real chunked strings use huge chunks — disk-page sized — and the small-chunk version survives only in textbooks.** That scheme gets its own post next.

## The 1-based versus 0-based tax

`ch[1]` is the first character of an `SString`; `s[0]` is the first character of a `char *`. Mixing them means subtracting one in your head, every time.

The cost is not on the CPU, it is on people. **Code that requires "think about it every time" tires the writer, makes the reader suspicious, and makes the reviewer miscount.** The textbook's choice had its reasons — one saved field in an era when memory was measured in kilobytes — but for new code today, `char *` plus a separate length is worth far more than the single byte it costs.

## What I took away

**1. Putting the length in `ch[0]` means giving up every C string function.** `strlen` treats the length byte as the first character; `printf("%s")` renders `0x0E` as an invisible control byte that still occupies space. **A custom invariant and the `'\0'`-based standard library are mutually exclusive — you have to take both halves of that deal, not pick one.**

**2. Measuring 15 instead of 14 was luck.** `ch[15]` happened to be `0x01`, `ch[16]` happened to be 0. Different flags, a different stack, and it is 14, 16, 17, or an out-of-bounds read. **"It ran correctly" and "the code is correct" are different statements.**

**3. Not writing a `'\0'` is a design decision, not an omission.** The space is `MAXSTRLEN + 1`, and that extra slot belongs to the length byte, not to a terminator. **Seeing "a missing `'\0'`" and adding one back merges two incompatible designs**: `ch[0]` is still the length, `strlen` still starts counting at the length byte, and nothing is fixed.

**4. One extra `int` buys safe interoperability.** In code that talks to external libraries, those four bytes are excellent value; in a string that never leaves its own module, they are pure overhead. **"Does this need to talk to the outside world" is the first question when choosing a representation.**

**5. Chunked strings are rare because of storage density.** Four characters per chunk against an eight-byte pointer is about 30%. Only very long strings with frequent middle insertions justify it. **Note that modern editors use a gap buffer, not chunks — same motive (avoid shifting the whole document), better execution.**

**6. Truncation has to be visible to the caller.** That is what `Concat`'s return value is for. **Silent truncation is the worst possible error handling**: data is missing, nothing reports a problem, and by the time a user notices incomplete content, a great deal of time has passed. Any interface that can "not fit" must return a bit dedicated to saying so.

## Where this departs from the textbook

- `MAXSTRLEN` is 255 in the textbook and 16 here, so truncation is visible in three lines of output instead of requiring a long input
- The textbook returns `Status` (`TRUE`/`FALSE`) from `Concat`; I return `int` 1/0 to avoid an extra include
- The textbook never asks what happens when a fixed-length string is mixed with C string functions; that `strlen` experiment is mine, and it is **the only way I have found to make "`ch[0]` is not a character" stick in memory**
- Section 4.2.3 says chunked strings have "low storage density" without a number; I computed 32% for a 64-bit machine and put it in the table above
