#!/bin/zsh
cd /tmp/cds || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o sqlist sqlist.c\n'
clang -std=c99 -Wall -Wextra -o sqlist sqlist.c
printf '%% ./sqlist\n'
./sqlist
