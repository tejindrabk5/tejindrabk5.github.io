#!/bin/zsh
cd /tmp/cds3/10-06 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o mr merge_radix.c && ./mr\n'
clang -std=c99 -Wall -Wextra -o mr merge_radix.c && ./mr
