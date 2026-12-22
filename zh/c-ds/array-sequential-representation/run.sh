#!/bin/zsh
cd /tmp/cds3/05-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o matrix matrix.c && ./matrix\n'
clang -std=c99 -Wall -Wextra -o matrix matrix.c && ./matrix
