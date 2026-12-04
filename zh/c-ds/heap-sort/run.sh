#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o heap heap.c\n'
clang -std=c99 -Wall -Wextra -o heap heap.c
printf '%% ./heap\n'
./heap
