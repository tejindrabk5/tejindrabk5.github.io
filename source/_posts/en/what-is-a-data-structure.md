---
title: "1.1 What a data structure actually is: eight books, two orderings, half the work"
date: 2026-12-10 06:00:00
tags: [C, data structures, search, textbook]
categories: [C Data Structures]
---

The first section of the textbook is nothing but examples: a library card catalogue, a tic-tac-toe position, a human-versus-machine game. It reads fine. Then you close the book and notice the examples contain no code at all, so you still have no idea what "data structure" is asking you to do at the keyboard.

So I turned the first example into a program. Eight books, stored in one table by accession number, plus a second table that indexes them by title. Then I looked up the same book in both and counted comparisons.

## The result first

Scanning the whole table to find *Probability Theory* takes six comparisons. Binary search over the title index takes one.

Same question, same data, one extra table of eight integers, and the comparison count drops from six to one. That eight-integer table is what the course is about. Not the data itself: the ordering relation between the records, and what that ordering costs you per operation.

## First attempt: the index can't find its own books

I built the index by hand, sorted by pinyin: 数据结构, 操作系统, 概率论, 高等数学, 高等数学, 理论力学, 离散数学, 线性代数.

Binary search was copied straight off the page: compare titles with `strcmp`, go right when the result is negative. It printed this:

```
title       linear  bsearch/pinyin  bsearch/strcmp
线性代数        4/4          3rd/4          3rd/4
数据结构        5/5          3rd/0          3rd/5
概率论         6/6          3rd/0          1st/6
```

Two books came back with accession number 0, which is my "not found" code. They were sitting on the shelf the whole time.

The problem hides inside the phrase "sorted". Binary search requires the table to be sorted *by the same order `strcmp` uses*. I sorted by pinyin; `strcmp` compares UTF-8 bytes:

```
>>> "数".encode(), "操".encode(), "概".encode()
(b'\xe6\x95\xb0', b'\xe6\x93\x8d', b'\xe6\xa6\x82')
```

All three start with `0xE6`, and the second byte `0x95 < 0x93` is false, so `strcmp("数据结构","操作系统") > 0`. To `strcmp`, 数据结构 sorts *after* 操作系统. My table looked like noise to it, so the search kept jumping the wrong way and ended in an empty range.

The fix is not to re-sort the table by hand: it is to make sorting and searching share one comparator.

```c
static int by_name(const void *a, const void *b) {
    return strcmp(shelf[*(const int *)a].name, shelf[*(const int *)b].name);
}
qsort(idx_strcmp, 8, sizeof idx_strcmp[0], by_name);
```

`qsort` produced the index `8 7 4 5 1 6 3 2`, which has nothing to do with my hand-sorted `5 8 6 1 3 2 7 4`. With that table, *Probability Theory* hits on the first comparison and *Data Structures* on the third.

![Terminal: cat -n over the source, two indexes and one comparator](/images/c-ds/what-is-a-data-structure/01-terminal-code.png)

![Terminal: the real run, pinyin index misses, strcmp index hits](/images/c-ds/what-is-a-data-structure/02-terminal-run.png)

## The three examples are three different relations

Looked at again, the textbook's three examples are making three separate points:

- Card catalogue: record follows record, one after another. A linear list.
- Tic-tac-toe: one position spawns five successors. A tree.
- Shortest path: cities connect to whichever cities they connect to. A graph.

What the course studies is not "books" or "board positions", but how those three shapes are laid out in memory and how many steps an operation costs once they are. That is what every post here does: copy the textbook's structure, then make the program count the steps.

## Why this section opens chapter one

Because it has to clear up one default misunderstanding first: a data structure is about relation, not about data. Sorted by accession number or by title, the elements never change; what changes is the order between them, and that order sets the cost of every lookup.

The rest of the book is that idea unfolded. Chapters 2 to 4 handle the "one after another" relation (lists, stacks, strings). Chapter 6 handles "one spawns many" (trees). Chapter 7 handles "anything may connect to anything" (graphs). Chapter 8 onward asks how those relations sit in memory and how that memory comes back.

So the homework this section leaves is not the three examples. It is a habit: on meeting any structure, ask which relation it encodes, then ask what one operation on that relation costs.

## Notes

**1. Sorting and searching must share one comparator.** This is not a best practice, it is a correctness precondition. A pinyin-sorted table searched with `strcmp` returns "not found" on data that is present. **Any claim of "it is sorted" deserves the follow-up question: sorted by whose order?** The production version of this trap: a database whose `ORDER BY` uses `utf8mb4_0900_ai_ci` while the application compares bytes. One table, two orders.

**2. `strcmp` compares bytes, not pinyin and not stroke count.** Chinese collation has to go through a locale (`strcoll`) or ICU. I assumed "sorted by pinyin" meant "sorted by pronunciation", but Chinese characters in UTF-8 are ordered by code point; `0xE6 0x95 0xB0` (数) and `0xE6 0x93 0x8D` (操) differ at the second byte. **Collation is a linguistics problem wearing a programming costume.**

**3. An index is space traded for comparisons.** Eight integers to remove five comparisons looks like a bad deal, but scale it: a table of a million records with an index of a thousand removes thousands of comparisons per lookup. **The question is always "operations saved versus bytes spent".**

**4. Eight elements prove nothing.** Six comparisons versus one feels enormous to a human and is noise to a CPU. **To show a structure earns its keep, push the scale to where the gap turns exponential** — which is why section 9.1 redoes this with a thousand-plus elements.

**5. Don't return 0 as "not found" unless your indices really start at 1.** The textbook's `LocateElem` returns 0 for failure because its positions are 1-based. C indices are 0-based; mixing the two conventions makes `0` mean both "the first element" and "failure", and no caller can tell them apart.

**6. Linear list, tree and graph are not three containers, they are three shapes of relation.** The textbook picked its examples well: one is "next", one is "derives", one is "connects arbitrarily". **Every algorithm in the remaining eleven chapters is answering "on this shape, how do I walk it with the fewest steps".**

## Where this departs from the textbook

This section has no algorithm and the textbook ships no code. `books.c` is mine, written only to turn "organisation affects efficiency" into a countable number. Eight elements is too small a sample for the two approaches to separate; section 9.1 rebuilds it with thousands of elements, where binary and linear search differ by orders of magnitude.
