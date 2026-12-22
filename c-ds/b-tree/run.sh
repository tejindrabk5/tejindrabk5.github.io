#!/bin/zsh
cd /tmp/cds3/09-04 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o btree btree.c && ./btree\n'
clang -std=c99 -Wall -Wextra -o btree btree.c && ./btree
