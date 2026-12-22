#!/bin/zsh
cd /tmp/cds3/03-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o stack stack.c\n'
clang -std=c99 -Wall -Wextra -o stack stack.c
printf '%% ./stack\n'
./stack
