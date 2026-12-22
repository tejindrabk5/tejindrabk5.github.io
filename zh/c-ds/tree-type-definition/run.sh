#!/bin/zsh
cd /tmp/cds3/06-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o tree tree.c && ./tree\n'
clang -std=c99 -Wall -Wextra -o tree tree.c && ./tree
