#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o linklist linklist.c\n'
clang -std=c99 -Wall -Wextra -o linklist linklist.c
printf '%% ./linklist\n'
./linklist
printf '\n%% ./cycle\n'
./cycle
