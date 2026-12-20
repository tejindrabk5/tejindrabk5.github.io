#!/bin/zsh
cd /tmp/cds3/10-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o quicksort quicksort.c && ./quicksort\n'
clang -std=c99 -Wall -Wextra -o quicksort quicksort.c && ./quicksort
