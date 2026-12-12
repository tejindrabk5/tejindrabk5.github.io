---
title: "4.2.3 Chunked linked strings: 19 characters take 60 bytes, a storage density of 32%"
date: 2026-12-13 06:40:00
tags: [C, data structures, strings, chunked linked string, storage density, textbook]
categories: [C Data Structures]
---

Strings have three storage schemes: fixed-length sequential, heap-allocated, chunked linked. The first two got the previous post, so this one covers chunks — **the only representation built for insertion and deletion, and the only one that wastes space conspicuously.**

```
原串 "Data_Structure_2026"（19 字符）
  5 个块： [Data] [_Str] [uctu] [re_2] [026_]  （_ 是块里没用的格子）

存储开销：
  块链串  = 5 块 × (4 字符 + 8 字节指针) = 60 字节，密度 32%
  定长顺序串 = 19 字符 + 4 字节长度 = 23 字节
```

![Source in the terminal: CHUNKSIZE, charAt and Index for chunked strings](/images/c-ds/chunked-linked-string/01-terminal-code.png)

## The structure: four characters and a pointer per chunk

```c
#define CHUNKSIZE 4
typedef struct Chunk { char ch[CHUNKSIZE]; struct Chunk *next; } Chunk;
typedef struct { Chunk *head, *tail; int length; } LString;
```

The textbook uses `CHUNKSIZE = 80`, roughly a disk block. I use 4 so the output makes it obvious that **the fifth chunk holds only three characters.**

**Nineteen characters over five chunks: the last chunk uses three slots and pads the fourth.** That padding is the internal fragmentation of a chunked string — it does not occur between chunks, it occurs **in the final chunk that never filled up.**

`StrAssign` has one branch that cannot be skipped:

```c
while (k < n || k == 0) {                       /* 空串也要留一个头块 */
    c = malloc(sizeof(Chunk));
    c->next = NULL;
    for (i = 0; i < CHUNKSIZE; i++) c->ch[i] = (k + i < n) ? p[k + i] : ' ';
    if (pre) pre->next = c; else s->head = c;
    s->tail = c; pre = c;
    k += CHUNKSIZE;
    if (n == 0) break;
}
```

The `k == 0` condition exists so that the empty string still gets a head chunk. Without it, an empty string has `head == NULL` and every function that walks from `head` needs a null check first. **Better to pay for one chunk here than to make every caller defensive** — the same reasoning as a dummy head node in an ordinary linked list.

## Storage density: where 32% comes from

Density is characters ÷ total bytes.

- Per chunk: four `char` plus an eight-byte pointer on a 64-bit machine = 12 bytes
- Five chunks = 60 bytes
- `19 / 60 = 31.7%`, rounded to 32%

For comparison, fixed-length: 19 bytes plus a 4-byte length = 23 bytes, density 82.6%. **The chunked version occupies nearly three times the space.**

The general form is `CHUNKSIZE / (CHUNKSIZE + 8)`:

| CHUNKSIZE | Bytes per chunk | Density |
|---|---|---|
| 4 | 12 | 33% |
| 8 | 16 | 50% |
| 16 | 24 | 67% |
| 80 | 88 | 91% |

That table explains why every real chunked string uses large chunks. **When chunks are small, pointer overhead dominates and density collapses into the low thirties; once a chunk is disk-page sized, the pointer is noise.** The small-chunk version in textbooks exists mainly because it fits in a diagram.

## Random access: the sore spot

```c
static char charAt(const LString *s, int pos) {
    Chunk *c = s->head;
    int skip = (pos - 1) / CHUNKSIZE, i;
    for (i = 0; i < skip && c; i++) c = c->next;
    return c->ch[(pos - 1) % CHUNKSIZE];
}
```

Fetching character 19 requires walking four `next` pointers. **A sequential string is O(1); a chunked string is O(n/CHUNKSIZE).**

```
第 1 个 = 'D'，第 5 个 = '_'，第 19 个 = '6'
```

The pairing of `(pos - 1) / CHUNKSIZE` with `(pos - 1) % CHUNKSIZE` is the only natural way to map a 1-based index onto chunks: **division gives the number of chunks to skip, modulo gives the offset inside one.** Switch to 0-based and it becomes `pos / CHUNKSIZE` and `pos % CHUNKSIZE` — mixing the two conventions is guaranteed to be wrong.

## Matching across chunks: the cost is walking the list per character

```
比较 11 次，"Struct" 首次出现在第 6 位
比较 19 次，"2026" 首次出现在第 16 位
比较 20 次，"tree" 没找到（返回 0）
```

`"Struct"` starts at position 6 and spans chunk 2 (`[_Str]`) and chunk 3 (`[uctu]`). Every character comparison calls `charAt`, and every `charAt` restarts from `head`. **Those 11 comparisons hide a great deal of redundant chunk-walking.** No real implementation does it that way: it copies the two adjacent chunks into a small temporary buffer and compares there, reducing chunk-walking from once per comparison to once per chunk.

`"2026"` sits at position 16, so the first fifteen positions fail on the first character (15 comparisons) and position 16 matches all four (4), totalling 19.

The 20 for `"tree"` is worth tracing by hand, because it shows what partial matches cost:

- Positions 1–6: first character is not `t`, one comparison each
- Position 3: `t` matches, `a` fails against `r` — two
- Position 7: `t` matches, `r` matches, `u` fails against `e` — three
- Position 11: `t` matches, `u` fails against `r` — two
- Every other position: one

Add them up and you get exactly 20. **Naive matching costs at least `(n - m + 1) × 1` and at worst `(n - m + 1) × m`** — the longer the pattern and the more its prefix resembles the text, the more expensive failure becomes. That is precisely the waste KMP removes in 4.3: no more starting over after a partial match.

![Running it: 19 characters in 5 chunks, storage density 32%](/images/c-ds/chunked-linked-string/02-terminal-run.png)

## So what is it actually good for

One sentence: **strings that are very long, edited frequently in the middle, and almost never randomly accessed.**

- Insert a character in the middle: find the chunk, drop the character in if there is room, split the chunk if there is not. **Two or three pointer updates instead of shifting the whole string.**
- A fixed-length string needs `memmove` over everything after the insertion point — `O(n)`, and the pain grows with the string.

Early text editors worked this way, cutting the document into fixed-size lines or blocks. Modern editors use a gap buffer instead, keeping a hole at the cursor position. **Identical motive — never shift the entire document for one edit — with the "chunk" replaced by a contiguous gap near the cursor.**

## What I took away

**1. Avoiding data movement is the only thing a chunked string wins.** It loses on everything else: space (32% density), random access (`O(n / chunk size)`), substring matching (crossing chunks). **A structure with one overwhelming advantage and universal weakness survives in narrow niches rather than becoming a general choice.** Understanding that is worth more than memorising the definition.

**2. Storage density is the hard limit, and small chunks make it worse.** 32% at four characters, 91% at eighty. **Real chunked strings therefore use disk-page-sized chunks, and small ones exist only in textbooks.** It also explains the textbook's choice of 80: that number was roughly a floppy or disk sector at the time. **Constants in textbooks often carry the hardware of their era inside them.**

**3. The `tail` pointer is mandatory.** Without it, every append walks to the end first, `O(n)`; with it, appending in `StrAssign` is `O(1)`. **This is why so many linked structures keep a `tail` even when they only ever append** — appending is the hottest operation, and dedicating a pointer to it is almost always worth it.

**4. Should unused chunk slots hold `'\0'` or spaces?** I use spaces so the printout is readable; the textbook uses `'\0'` so `strlen` stops there. **What matters is consistency: traversal must be bounded by `length`, never by inspecting chunk contents** — otherwise padding spaces and genuine spaces become indistinguishable, and `"a b"` looks exactly like `"a"` plus padding.

**5. The `length` field is redundant and still mandatory.** Without it, every length query walks the list, `O(n / chunk size)`. **Trading space for time is always worth it in a structure where length is queried constantly** — and length is queried constantly in almost every structure: emptiness checks, bounds checks, allocation, printing.

**6. Nobody uses chunked strings in C, but the idea lives on elsewhere.** Redis's SDS is "length plus character array", not chunks; but Redis's quicklist is a doubly linked list whose nodes each hold a ziplist — **big blocks containing small blocks, exactly the chunked-string idea.** The value of studying a "useless" structure is often recognising its descendants.

## Where this departs from the textbook

- `CHUNKSIZE` is 80 in the textbook and 4 here, so five chunks and an unfilled tail chunk fit on one line of output
- The textbook's `StrAssign` allocates whole chunks directly; I added the empty-string-gets-a-head-chunk branch
- The textbook never computes storage density; I worked out both the measured 32% on a 64-bit machine and the general formula
- The textbook's `Index` uses `StrLength` and per-character `charAt`; I added a comparison counter, because **"how many comparisons" is the only way to quantify what crossing chunks actually costs**
