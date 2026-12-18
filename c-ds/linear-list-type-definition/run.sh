#!/bin/zsh
cd /tmp/cds3/02-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o union union.c\n'
clang -std=c99 -Wall -Wextra -o union union.c
printf '%% ./union\n'
./union
