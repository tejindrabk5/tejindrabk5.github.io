#!/bin/zsh
cd /tmp/cds3/10-07 || exit 1
clear
printf '%% clang -std=c99 -O0 -Wall -Wextra -o sort_all sort_all.c && ./sort_all\n'
clang -std=c99 -O0 -Wall -Wextra -o sort_all sort_all.c && ./sort_all
