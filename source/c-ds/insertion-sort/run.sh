#!/bin/zsh
cd /tmp/cds3/10-02 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o insert_sort insert_sort.c && ./insert_sort\n'
clang -std=c99 -Wall -Wextra -o insert_sort insert_sort.c && ./insert_sort
