#!/bin/zsh
cd /tmp/cds3/01-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o books books.c\n'
clang -std=c99 -Wall -Wextra -o books books.c
printf '%% ./books\n'
./books
