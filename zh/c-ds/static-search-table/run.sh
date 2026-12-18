#!/bin/zsh
cd /tmp/cds3/09-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o ss static_search.c -lm\n'
clang -std=c99 -Wall -Wextra -o ss static_search.c -lm
printf '%% ./ss\n'
./ss
