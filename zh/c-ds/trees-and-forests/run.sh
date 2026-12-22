#!/bin/zsh
cd /tmp/cds3/06-04 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o forest forest.c && ./forest\n'
clang -std=c99 -Wall -Wextra -o forest forest.c && ./forest
