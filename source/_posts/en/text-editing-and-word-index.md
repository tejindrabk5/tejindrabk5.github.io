---
title: "4.4 Text editing and word indexes: 13 distinct words, 18 occurrences, and structure found in one lookup"
date: 2026-12-14 06:40:00
tags: [C, data structures, strings, word index, inverted index, textbook]
categories: [C Data Structures]
---

Section 4.4 is chapter 4's only applied section: it takes string storage and string matching and points them at two real jobs — text editing and a word index.

Text editing (inserting and deleting characters inside a string) was covered by the chunked-string post, so this one does the index: **the word index is the prototype of the inverted file in chapter 12, and the table at the very bottom of every search engine.** For each word, record which lines it appears on.

```
待索引的文本：
  1: data structure is a way to organize data
  2: the structure of data matters
  3: a good structure saves time

词索引表（13 个不同词，共 18 个词次）：
  data       出现 2 行： 1 2
  structure  出现 3 行： 1 2 3
  is         出现 1 行： 1
  a          出现 2 行： 1 3
  way        出现 1 行： 1
  ...
  saves      出现 1 行： 3
  time       出现 1 行： 3
```

![Source in the terminal: building the word table and appending line numbers](/images/c-ds/text-editing-and-word-index/01-terminal-code.png)

## Three steps: split, normalise, record

```c
static int find_or_add(const char *w) {
    int i;
    for (i = 0; i < ntab; i++) if (!strcmp(tab[i].word, w)) return i;
    strcpy(tab[ntab].word, w); tab[ntab].n = 0; return ntab++;
}
static void add_line(int w, int ln) {
    int i;
    for (i = 0; i < tab[w].n; i++) if (tab[w].lines[i] == ln) return;   /* 同一行只记一次 */
    tab[w].lines[tab[w].n++] = ln;
}
```

`find_or_add` does two things: return the existing slot if the word is already there, append a new one otherwise. **That is the whole of deduplication** — a linear scan standing in for a hash table, for reasons covered below.

The interesting part is the "record each line only once" check inside `add_line`. `data` appears twice on line 1 (once at the start, once at the end). Without that check the index would hold `data: 1 1 2`, and the reported "appears on 2 lines" would really be three occurrences. **Term frequency — how many times a word occurs in the text — and document frequency — how many documents or lines contain it — are two completely different quantities, and almost every index gets them confused at some point.**

Search engines use both, for different purposes: term frequency feeds relevance scoring (the TF in TF-IDF), document frequency measures how informative the word is (the IDF). **Mixing them raises no error; it just quietly makes ranking worse** — the hardest class of bug, because every individual row still looks correct.

## Where 13 and 18 come from

The three sentences hold 8, 5 and 5 words respectively: 18 occurrences, countable by hand. `data structure is a way to organize data` is eight words, `the structure of data matters` is five, `a good structure saves time` is five.

Thirteen distinct words, countable incrementally:

| Line | Words on the line | New | Distinct so far |
|---|---|---|---|
| 1 | data structure is a way to organize data | 7 (`data` repeats) | 7 |
| 2 | the structure of data matters | 3 | 10 |
| 3 | a good structure saves time | 3 | 13 |

**The gap between 18 and 13 is five repetitions**: `data` once within line 1, `structure` twice, `data` again on line 2, `a` again on line 3. **Compression is nothing more than collapsing repetitions into "store once, keep a list of positions"** — which is exactly what an inverted index does at document scale.

## One lookup versus a full scan

```
  查 structure  → 行 1 2 3
  查 data       → 行 1 2
  查 time       → 行 3
  查 tree       → 表里没有，得全文本扫一遍
```

Finding `structure` means one linear pass over thirteen words (at most thirteen `strcmp` calls), after which the three line numbers are read straight out. **Without the index you scan three lines and eighteen words, comparing each one, while maintaining a "which line am I on" counter by hand.**

Do not let that comparison flatter the design, though. **A linear scan over thirteen words and a linear scan over a million words are the same code, just eighty thousand times slower — both are O(n).** Real systems add a second layer on top of the index: a hash table (chapter 9) or a B-tree (9.4).

Which is exactly where this section sits in the book: **it is the first level of a two-level structure.** Level one collapses documents into "word → lines". Level two collapses the word table into O(1) or O(log n) lookup. **Search engines, database indexes, even a Redis dictionary are all combinations of these two levels.** Without level two the design dies as soon as data grows; without level one there is nothing to index.

![Running it: thirteen distinct words, eighteen occurrences](/images/c-ds/text-editing-and-word-index/02-terminal-run.png)

## Two implementation traps

**The first is `char word[16]` with `strcpy`.** Any word longer than fifteen characters — `internationalization` (twenty), `characterization`, `telecommunication` — writes straight through the struct and lands on the next entry's `lines` array. **This overflow is nasty precisely because nothing crashes**: the index just loses a few rows, or a line number turns into garbage.

There are only two fixes: store the length and allocate exactly (`malloc(strlen(w) + 1)`), or use `strncpy` and check whether it truncated. **A fixed buffer plus `strcpy` is the oldest class of vulnerability in C, and parsers and indexers produce it more than anything else.**

**The second is `int lines[MAXLINE]` with `MAXLINE = 6`.** Three lines of demo text, six slots, plenty. Point it at a hundred-thousand-line book and the words that appear on every line — `the`, `a`, `of` — fill six slots and then either silently drop the rest of their line numbers or write out of bounds. **A real inverted list must be variable-length**: grow the array by doubling, or use a linked list, which is what the textbook does.

**"Enough capacity" is always only enough for the data in front of you.**

## A number worth computing: what the linear scan actually costs

Thirteen words means an average of `(13+1)/2 = 7` comparisons. A million words means half a million. **And each comparison is a `strcmp`, not an integer compare** — `strcmp` walks characters, and it is very common for two words to share their first three letters before the order is decided.

Put a time on it. Say 50 nanoseconds per `strcmp` including a cache miss; 500,000 of them is 25 milliseconds. **Tolerable — for one query.** A search request looks up five to ten words, and at a thousand queries per second, 25 ms × 8 × 1000 is far beyond a single core.

That is what "the data structure sets the ceiling" means concretely: **same logic, different index, 25 milliseconds becomes 50 nanoseconds — a factor of half a million.** And the change touches only how the word table is stored; not a line of business logic moves.

## What I took away

**1. An index trades space for time, and the bill is maintenance.** Building it scans the whole text once; editing the text requires updating it (or the line numbers go stale); a large table needs its own index. **Incremental indexing, segment merging, deletion tombstones — all of it exists to pay those three bills.**

**2. Tokenisation is the hardest part of Chinese indexing, and the textbook's biggest anachronism.** I split on non-letters with `isalpha`, which works because English has spaces and punctuation. Chinese has no word boundaries: whether `中国人民银行` is one token or three decides whether the index is usable at all, so a segmenter comes first. **`ExtractWord` assumes "words consist of letters and are separated by non-letters" — true for English, completely false for Chinese.**

**3. `tolower` is mandatory, not optional.** Without it `Data` and `data` are two different words: the table doubles in size and queries silently miss rows. **Step one of every text index is normalisation — lowercase, strip punctuation, drop stop words, and the order matters.**

**4. Array or linked list for the line numbers depends on how often a word occurs, which you cannot know before building.** The textbook uses a linked list because it must work for arbitrary text; I use a fixed array because this text has three lines. **Ask whether the upper bound is estimable; if it is not, the structure has to be variable-length.**

**5. This section and the inverted file in chapter 12 are the same object.** A word index is an inverted table keyed by word; an inverted file is an inverted table keyed by any attribute — author, year, tag. **Read this, then read 12.4, and you will find only the field name changed.**

**6. An index is not free; it converts write cost into read cost.** Building is O(N), each lookup is O(log V) or O(1) in the vocabulary size V. **Read-heavy workloads win big, write-heavy workloads lose** — which is why log systems usually partition by time instead of building a full-text index.

## Where this departs from the textbook

- The textbook's `WordList` is "word plus a linked list of lines"; mine is "word plus a fixed array of lines", so that thirteen words fit on one screen
- `ExtractWord` splits by character class; I added `tolower` for case normalisation, without which the index is not even correct
- The textbook stops at building the table; I added four query cases, one of them (`tree`) deliberately absent, to show the degraded path when the index has no entry
- The textbook never counts distinct words or total occurrences; I report 13 and 18 specifically to explain term frequency versus document frequency
- I skip 4.4.1, the text-editing half — the chunked-string post already covers why you would avoid shifting the whole string
